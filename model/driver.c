/*
 * CPython microbenchmark only. The direct build includes one machine.
 * A reusable build has no model sources. CPYTHON_DRIVER selects full API tuple access.
 * bind() accepts addresses from the trusted benchmark in this process only.
 */
#if !defined(STATIC_MODEL) && !defined(CPYTHON_DRIVER)
#define Py_LIMITED_API 0x03070000
#endif
#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "bridge.h"
#ifdef STATIC_MODEL
#include "entry.c"
#endif

#if defined(STATIC_MODEL) || defined(CPYTHON_DRIVER)
#define ROW_SIZE(row) PyTuple_GET_SIZE(row)
#define ROW_ITEM(row, i) PyTuple_GET_ITEM(row, i)
#else
#define ROW_SIZE(row) PyTuple_Size(row)
#define ROW_ITEM(row, i) PyTuple_GetItem(row, i)
#endif

#define MAX_CELLS 16
#define CAPSULE_NAME "benchmark.session"

typedef struct {
    PyObject *owner;
    const Program *ops;
    void *memory;
} Session;

static void release_session(PyObject *capsule) {
    Session *s = PyCapsule_GetPointer(capsule, CAPSULE_NAME);
    if (s) {
        Py_DECREF(s->owner);
        PyMem_Free(s);
    }
}

static PyObject *step_failure(Session *s, int code) {
    if (code == -2)
        PyErr_SetString(PyExc_ValueError, "Outside the experimental domain");
    else if (code < 0)
        PyErr_SetString(PyExc_ValueError, "Bad event id");
    else
        PyErr_SetString(PyExc_RuntimeError, s->ops->error(s->memory));
    return NULL;
}

static PyObject *step(PyObject *self, PyObject *row) {
    Session *s = PyCapsule_GetPointer(self, CAPSULE_NAME);
    if (!s)
        return NULL;
#ifdef STATIC_MODEL
    const Program *ops = &program;
#else
    const Program *ops = s->ops;
#endif
    const Py_ssize_t length = PyTuple_CheckExact(row) ? ROW_SIZE(row) : -1;
    if (length != (Py_ssize_t)ops->columns) {
        PyErr_SetString(PyExc_TypeError, "Expected a complete input tuple");
        return NULL;
    }
    Cell inputs[MAX_CELLS], out;
    for (Py_ssize_t i = 0; i < length; ++i) {
        PyObject *v = ROW_ITEM(row, i);
        if (ops->kinds[i] == 'i' && PyLong_CheckExact(v)) {
            inputs[i].i = PyLong_AsLongLong(v);
            if (inputs[i].i == -1 && PyErr_Occurred())
                return NULL;
        } else if (ops->kinds[i] == 'd' && PyFloat_CheckExact(v)) {
            inputs[i].d = PyFloat_AsDouble(v);
        } else {
            PyErr_SetString(PyExc_TypeError, "Unexpected numeric type");
            return NULL;
        }
    }
#ifdef STATIC_MODEL
    int code = step_impl(s->memory, inputs, &out);
#else
    int code = ops->step(s->memory, inputs, &out);
#endif
    if (code != 1)
        return step_failure(s, code);
    if (ops->is_float)
        return PyFloat_FromDouble(out.d);
    return PyLong_FromLongLong(out.i);
}

static PyMethodDef step_method = {"step", step, METH_O, "Advance once and return one output."};

#if (defined(BIND_SHAPES) || defined(BIND_DOUBLE)) && !defined(STATIC_MODEL)
#include "shapes.h"
#else
static PyMethodDef *choose_method(const Program *ops) {
    (void)ops;
    return &step_method;
}
#endif

static PyObject *bind_step(PyObject *self, PyObject *arguments) {
    PyObject *owner, *table, *memory;
    (void)self;
    if (!PyArg_ParseTuple(arguments, "OOO", &owner, &table, &memory))
        return NULL;
#ifdef STATIC_MODEL
    const Program *ops = &program;
#else
    const Program *ops = PyLong_AsVoidPtr(table);
    if (!ops || PyErr_Occurred())
        return NULL;
#endif
    void *ptr = PyLong_AsVoidPtr(memory);
    if (!ptr || PyErr_Occurred())
        return NULL;
    if (ops->columns > MAX_CELLS) {
        PyErr_SetString(PyExc_ValueError, "Too many columns for this benchmark");
        return NULL;
    }
    Session *s = PyMem_Malloc(sizeof(*s));
    if (!s)
        return PyErr_NoMemory();
    s->ops = ops;
    s->memory = ptr;
    Py_INCREF(owner);
    s->owner = owner;
    PyObject *handle = PyCapsule_New(s, CAPSULE_NAME, release_session);
    if (!handle) {
        Py_DECREF(owner);
        PyMem_Free(s);
        return NULL;
    }
    PyObject *fn = PyCFunction_NewEx(choose_method(ops), handle, NULL);
    Py_DECREF(handle);
    return fn;
}

static PyMethodDef methods[] = {
    {"bind", bind_step, METH_VARARGS, "Bind private benchmark addresses."},
    {NULL, NULL, 0, NULL}
};

#ifdef STATIC_MODEL
#define MODULE_NAME "direct"
#define INIT_NAME PyInit_direct
#else
#define MODULE_NAME "driver"
#define INIT_NAME PyInit_driver
#endif
static struct PyModuleDef module = {
    PyModuleDef_HEAD_INIT, MODULE_NAME, NULL, -1, methods, NULL, NULL, NULL, NULL
};

/* Python 3.7 headers can omit default ELF visibility for module init. */
#if !defined(_WIN32) && (defined(__GNUC__) || defined(__clang__))
__attribute__((visibility("default")))
#endif
PyMODINIT_FUNC INIT_NAME(void) {
    return PyModule_Create(&module);
}
