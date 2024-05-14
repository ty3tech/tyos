


def first(list, predicate = None):
    for i in list:
        if not predicate or predicate(i):
            return i
    return None

def last(list, predicate = None):
    i = len(list) - 1
    while i >= 0:
        if not predicate or predicate(list[i]):
            return list[i]
        else:
            i -= 1
    return None

def where(list, predicate):
    r = []
    for i in list:
        if predicate(i):
            r.append(i)
    return r

def any(list, predicate = None):
    for i in list:
        if not predicate or predicate(i):
            return True
    return False

def extend(list, *values):
    list.extend(values)
    return list