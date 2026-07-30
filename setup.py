from setuptools import setup, Extension

sensor_analysis = Extension(
    "sensor_analysis",
    sources=["q3_sensor_analysis.c"],
)

setup(
    name="sensor_analysis",
    version="1.0",
    description="C extension for smart agriculture sensor statistics",
    ext_modules=[sensor_analysis],
)
