def cleanup():
    try:
        pass
    finally:
        pass


def recover(value):
    try:
        return int(value)
    except TypeError:
        return 0
    except ValueError:
        return -1


def classify(x):
    if x > 0:
        return 1
    elif x == 0:
        return 0
    else:
        return -1
