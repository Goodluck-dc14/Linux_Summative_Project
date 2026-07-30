#define PY_SSIZE_T_CLEAN
#include <Python.h>

static int ensure_numeric_sequence(PyObject *seq, Py_ssize_t *out_len)
{
    Py_ssize_t n;
    Py_ssize_t i;

    if (!PyList_Check(seq) && !PyTuple_Check(seq)) {
        PyErr_SetString(PyExc_TypeError, "data must be a list or tuple of numbers");
        return -1;
    }

    n = PySequence_Size(seq);
    if (n < 0) {
        return -1;
    }
    if (n == 0) {
        PyErr_SetString(PyExc_ValueError, "dataset must not be empty");
        return -1;
    }

    for (i = 0; i < n; i++) {
        PyObject *item = PySequence_GetItem(seq, i);
        double value;
        if (item == NULL) {
            return -1;
        }
        value = PyFloat_AsDouble(item);
        Py_DECREF(item);
        if (value == -1.0 && PyErr_Occurred()) {
            PyErr_SetString(PyExc_TypeError, "all elements must be numeric");
            return -1;
        }
    }

    *out_len = n;
    return 0;
}

static int get_value_at(PyObject *seq, Py_ssize_t index, double *out)
{
    PyObject *item = PySequence_GetItem(seq, index);
    double value;
    if (item == NULL) {
        return -1;
    }
    value = PyFloat_AsDouble(item);
    Py_DECREF(item);
    if (value == -1.0 && PyErr_Occurred()) {
        return -1;
    }
    *out = value;
    return 0;
}

static PyObject *sensor_average(PyObject *self, PyObject *args)
{
    PyObject *data_obj;
    Py_ssize_t n;
    Py_ssize_t i;
    double sum = 0.0;

    (void)self;
    if (!PyArg_ParseTuple(args, "O", &data_obj)) {
        return NULL;
    }
    if (ensure_numeric_sequence(data_obj, &n) < 0) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        double value;
        if (get_value_at(data_obj, i, &value) < 0) {
            return NULL;
        }
        sum += value;
    }
    return PyFloat_FromDouble(sum / (double)n);
}

static PyObject *sensor_range_value(PyObject *self, PyObject *args)
{
    PyObject *data_obj;
    Py_ssize_t n;
    Py_ssize_t i;
    double min_v;
    double max_v;

    (void)self;
    if (!PyArg_ParseTuple(args, "O", &data_obj)) {
        return NULL;
    }
    if (ensure_numeric_sequence(data_obj, &n) < 0) {
        return NULL;
    }
    if (get_value_at(data_obj, 0, &min_v) < 0) {
        return NULL;
    }
    max_v = min_v;
    for (i = 1; i < n; i++) {
        double value;
        if (get_value_at(data_obj, i, &value) < 0) {
            return NULL;
        }
        if (value < min_v) {
            min_v = value;
        }
        if (value > max_v) {
            max_v = value;
        }
    }
    return PyFloat_FromDouble(max_v - min_v);
}

static PyObject *sensor_variance(PyObject *self, PyObject *args)
{
    PyObject *data_obj;
    Py_ssize_t n;
    Py_ssize_t i;
    double sum = 0.0;
    double mean;
    double accum = 0.0;

    (void)self;
    if (!PyArg_ParseTuple(args, "O", &data_obj)) {
        return NULL;
    }
    if (ensure_numeric_sequence(data_obj, &n) < 0) {
        return NULL;
    }
    if (n < 2) {
        PyErr_SetString(PyExc_ValueError, "sample variance requires at least two values");
        return NULL;
    }
    for (i = 0; i < n; i++) {
        double value;
        if (get_value_at(data_obj, i, &value) < 0) {
            return NULL;
        }
        sum += value;
    }
    mean = sum / (double)n;
    for (i = 0; i < n; i++) {
        double value;
        double diff;
        if (get_value_at(data_obj, i, &value) < 0) {
            return NULL;
        }
        diff = value - mean;
        accum += diff * diff;
    }
    return PyFloat_FromDouble(accum / (double)(n - 1));
}

static PyObject *sensor_count_above(PyObject *self, PyObject *args)
{
    PyObject *data_obj;
    double limit;
    Py_ssize_t n;
    Py_ssize_t i;
    long count = 0;

    (void)self;
    if (!PyArg_ParseTuple(args, "Od", &data_obj, &limit)) {
        return NULL;
    }
    if (ensure_numeric_sequence(data_obj, &n) < 0) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        double value;
        if (get_value_at(data_obj, i, &value) < 0) {
            return NULL;
        }
        if (value > limit) {
            count++;
        }
    }
    return PyLong_FromLong(count);
}

static PyObject *sensor_statistics(PyObject *self, PyObject *args)
{
    PyObject *data_obj;
    Py_ssize_t n;
    Py_ssize_t i;
    double sum = 0.0;
    double min_v;
    double max_v;
    double avg;

    (void)self;
    if (!PyArg_ParseTuple(args, "O", &data_obj)) {
        return NULL;
    }
    if (ensure_numeric_sequence(data_obj, &n) < 0) {
        return NULL;
    }
    if (get_value_at(data_obj, 0, &min_v) < 0) {
        return NULL;
    }
    max_v = min_v;
    for (i = 0; i < n; i++) {
        double value;
        if (get_value_at(data_obj, i, &value) < 0) {
            return NULL;
        }
        sum += value;
        if (value < min_v) {
            min_v = value;
        }
        if (value > max_v) {
            max_v = value;
        }
    }
    avg = sum / (double)n;
    return Py_BuildValue("{s:n,s:d,s:d,s:d}",
                         "samples", n,
                         "average", avg,
                         "minimum", min_v,
                         "maximum", max_v);
}

static PyMethodDef SensorMethods[] = {
    {"average", sensor_average, METH_VARARGS, "Return arithmetic mean of sensor readings."},
    {"range_value", sensor_range_value, METH_VARARGS, "Return max minus min of sensor readings."},
    {"variance", sensor_variance, METH_VARARGS, "Return sample variance of sensor readings."},
    {"count_above", sensor_count_above, METH_VARARGS, "Count readings greater than limit."},
    {"statistics", sensor_statistics, METH_VARARGS, "Return samples, average, minimum, maximum."},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef sensor_analysis_module = {
    PyModuleDef_HEAD_INIT,
    "sensor_analysis",
    "High-performance sensor statistics implemented in C.",
    -1,
    SensorMethods
};

PyMODINIT_FUNC PyInit_sensor_analysis(void)
{
    return PyModule_Create(&sensor_analysis_module);
}
