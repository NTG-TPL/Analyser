class Outer:
    def before(self):
        return 0

    class Inner:
        def inside(self):
            return 1

    @staticmethod
    def outside():
        return 2


class Other:
    class Inner:
        def another(self):
            return 4


def standalone():
    return 3
