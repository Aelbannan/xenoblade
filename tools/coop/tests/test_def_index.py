"""def_index finds the body of a compiled symbol. One test per reason a function was once "unlocated"."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3]))

from tools.coop.def_index import Tree, index_text, symbol_name  # noqa: E402


def names(text: str) -> list[str]:
    return [d.qualified for d in index_text("x.cpp", text).definitions]


class TestIndexText(unittest.TestCase):
    def test_namespace_and_class_bodies(self):
        self.assertEqual(names(
            "namespace cf {\n"
            "    class A : public B<int> {\n"
            "    public:\n"
            "        A() : mX(0) {}\n"
            "        virtual ~A() {}\n"
            "        int get() const { if (mX) { return 1; } return 0; }\n"
            "        void declared();\n"
            "        enum { ONE, TWO };\n"
            "        struct In { void f() {} };\n"
            "    };\n"
            "    static const int sTable[] = {1, 2};\n"
            "    void A::declared() {}\n"
            "}\n"),
            ["cf::A::A", "cf::A::~A", "cf::A::get", "cf::A::In::f", "cf::A::declared"])

    def test_class_heads(self):
        classes = index_text("x.hpp", "template <class T> class Box : public A<T> { int x; };\n"
                             "struct __declspec(align(4)) Out::In { int x; };\nunion { int a; };\n").classes
        self.assertEqual(sorted(classes), [("Box",), ("Out", "In")])

    def test_scope_written_twice(self):
        self.assertEqual(names("namespace cf {\nvoid cf::A::f() {}\n}\n"), ["cf::A::f"])

    def test_head_on_several_lines(self):
        d = index_text("x.cpp", "int a;\nstatic void\nA::f(int x,\n     int y)\n{\n}\n").definitions
        self.assertEqual([(x.qualified, x.first, x.last, x.nested) for x in d], [("A::f", 2, 6, False)])

    def test_constructor_with_initializers(self):
        self.assertEqual(names("A::A(int x)\n    : B(x), mY(g(x)) {\n}\n"), ["A::A"])

    def test_operators(self):
        self.assertEqual(names(
            "A& A::operator=(const A& o) { return *this; }\n"
            "bool operator<(const A& a, const A& b) { return true; }\n"
            "void B::operator()(int) {}\n"
            "void* operator new[](u32 n) { return 0; }\n"
            "struct C { operator GXColor() const { return c; } int& operator[](int i) { return a[i]; } };\n"),
            ["A::operator=", "operator<", "B::operator()", "operator new[]", "C::operator GXColor", "C::operator[]"])

    def test_templates(self):
        self.assertEqual(names(
            "template <typename T, int N = (4 > 3)>\nT* Box<T, N>::get() { return p; }\n"
            "template <> void Box<int, 2>::f() {}\n"), ["Box::get", "Box::f"])

    def test_attributes_and_returned_array(self):
        self.assertEqual(names(
            "__declspec(weak) void f() {}\n"
            "Palette* (*getTables())[3] {\n    return t;\n}\n"
            "asm void g() {\n    nop\n}\n"), ["f", "getTables", "g"])

    def test_friend_defined_in_a_class_is_no_member(self):
        self.assertEqual(names(
            "namespace ut {\nclass It {\n    friend bool operator==(It a, It b) { return true; }\n};\n}\n"),
            ["ut::operator=="])

    def test_brace_opened_on_both_sides_of_an_if(self):
        self.assertIn("main", names("#if A\nvoid main() {\n#else\nint main() {\n#endif\n    f();\n}\n"))

    def test_no_definitions(self):
        self.assertEqual(names("void f();\nint x = {0};\nextern \"C\" {\nvoid g();\n}\nclass A;\n"), [])


class TestSymbolName(unittest.TestCase):
    def test_names(self):
        for symbol, want in {
            "Move__22CTTask<12CUICfManager>Fv": "CTTask::Move",
            "__ct__Q22cf1AFv": "cf::A::A",
            "__dt__Q215@unnamed@x_cpp@1AFv": "A::~A",
            "__as__1AFRC1A": "A::operator=",
            "__op8_GXColor__Q22ml5CCol4CFv": "ml::CCol4::operator GXColor",
            "set<8_GXColor>__13CMsgParam<32>FUl_v": "CMsgParam::set",
            "PSVECMag": "PSVECMag",
            "__shr2i": "__shr2i",
        }.items():
            n = symbol_name(symbol)
            self.assertEqual("::".join((*n.scope, n.name)), want, symbol)


class TestFind(unittest.TestCase):
    FILES = {
        "src/a.cpp": "using namespace cf;\nvoid A::own() {}\nA::A(int) {}\n"
                     "struct Local { Local(int); };\nint get() { return 2; }\n",
        "src/b.cpp": "void cf::A::moved() {}\n",
        "inc/a.hpp": "namespace cf {\n"
                     "class A {\npublic:\n    A(int);\n    int get() { return 1; }\n    void own();\n"
                     "    void moved();\n    void lost();\n    TYPE_DECL(A)\n};\n"
                     "class B { public: ~B(); };\n"
                     "}\n",
        "inc/rtti.h": "#define TYPE_IMPL(T) \\\n    const char* typeName() const { \\\n        return #T; }\n"
                      "#define TYPE_DECL(T) TYPE_IMPL(T) int x;\n",
        "inc/list": "namespace std {\ntemplate <class T> void sort(T a, T b) {}\n}\n",
    }

    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        for path, text in self.FILES.items():
            p = Path(td.name) / path
            p.parent.mkdir(exist_ok=True)
            p.write_text(text)
        self.tree = Tree(Path(td.name), ("inc",), ("src",))

    def check(self, symbol: str, how: str, path: str | None = None, line: int | None = None):
        found = self.tree.find("src/a.cpp", symbol)
        self.assertEqual(found.how, how, symbol)
        if path:
            self.assertEqual((found.bodies[0].path, found.bodies[0].first), (path, line))

    def test_source_file_under_using_namespace(self):
        self.check("own__Q22cf1AFv", "source", "src/a.cpp", 2)

    def test_other_class_of_the_same_name_is_not_taken(self):
        self.check("own__Q22cf1BFv", "missing")

    def test_free_function_is_not_taken_for_a_member(self):
        self.check("get__Q22cf1AFv", "header", "inc/a.hpp", 5)
        self.check("get__Fv", "source", "src/a.cpp", 5)

    def test_inline_member_and_template_in_a_header(self):
        self.check("get__Q22cf1AFv", "header", "inc/a.hpp", 5)
        self.check("sort<Pi>__3stdFPiPi_v", "header", "inc/list", 2)

    def test_member_written_by_a_macro_that_uses_a_macro(self):
        self.check("typeName__Q22cf1ACFv", "macro", "inc/rtti.h", 1)

    def test_defined_in_another_file_than_the_registry_says(self):
        self.check("moved__Q22cf1AFv", "elsewhere", "src/b.cpp", 1)

    def test_written_by_the_compiler(self):
        self.check("@8@own__Q22cf1AFv", "thunk")
        self.check("__sinit_\\a_cpp", "static_init")
        self.check("__arraydtor$12", "array_dtor")
        self.check("__dt__Q22cf1AFv", "implicit")
        self.check("__as__Q22cf1AFRCQ22cf1A", "implicit")
        self.check("__ct__Q22cf1AFRCQ22cf1A", "implicit")  # A(int) is not the copy constructor

    def test_declared_but_not_found_is_no_function_of_the_compiler(self):
        self.check("lost__Q22cf1AFv", "missing")
        self.check("__dt__Q22cf1BFv", "missing")
        self.check("__dt__7UnknownFv", "missing")


if __name__ == "__main__":
    unittest.main()
