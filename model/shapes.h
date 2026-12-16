/* Optional, model-independent fast paths selected once from the validated layout.
 * Same row contract and failures as step(). */
static inline PyObject *step_known(PyObject *self, PyObject *row, int width, int floating) {
    Session *s = PyCapsule_GetPointer(self, CAPSULE_NAME);
    if (!s)
        return NULL;
    if (!PyTuple_CheckExact(row) || ROW_SIZE(row) != width) {
        PyErr_SetString(PyExc_TypeError, "Expected a complete input tuple");
        return NULL;
    }
    Cell input[3], output;
    for (int i = 0; i < width; ++i) {
        PyObject *v = ROW_ITEM(row, i);
        if (floating && PyFloat_CheckExact(v)) {
            input[i].d = PyFloat_AsDouble(v);
        } else if (!floating && PyLong_CheckExact(v)) {
            input[i].i = PyLong_AsLongLong(v);
            if (input[i].i == -1 && PyErr_Occurred())
                return NULL;
        } else {
            PyErr_SetString(PyExc_TypeError, "Unexpected numeric type");
            return NULL;
        }
    }
    int code = s->ops->step(s->memory, input, &output);
    if (code != 1)
        return step_failure(s, code);
    if (floating)
        return PyFloat_FromDouble(output.d);
    return PyLong_FromLongLong(output.i);
}

static PyObject *one_double(PyObject *s, PyObject *row) { return step_known(s, row, 1, 1); }
#ifdef BIND_SHAPES
static PyObject *one_int(PyObject *s, PyObject *row) { return step_known(s, row, 1, 0); }
static PyObject *two_ints(PyObject *s, PyObject *row) { return step_known(s, row, 2, 0); }
static PyObject *three_ints(PyObject *s, PyObject *row) { return step_known(s, row, 3, 0); }

#endif

static PyMethodDef *choose_method(const Program *ops) {
    static PyMethodDef doubles = {"step", one_double, METH_O, NULL};
#ifdef BIND_SHAPES
    static PyMethodDef integers[] = {
        {"step", one_int, METH_O, NULL},
        {"step", two_ints, METH_O, NULL},
        {"step", three_ints, METH_O, NULL},
    };
#endif
    if (ops->is_float && ops->columns == 1 && ops->kinds[0] == 'd')
        return &doubles;
#ifdef BIND_SHAPES
    if (!ops->is_float && ops->columns >= 1 && ops->columns <= 3) {
        for (size_t i = 0; i < ops->columns; ++i) {
            if (ops->kinds[i] != 'i')
                return &step_method;
        }
        return &integers[ops->columns - 1];
    }
#endif
    return &step_method;
}
