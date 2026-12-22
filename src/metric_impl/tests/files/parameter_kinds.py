class Example:
    def method(self, a: Type = default, /, *, b: Other, **kwargs):
        return a, b


def variadic(a, b, c=default, *args, **kwargs):
    return """text

# still in the string
"""
