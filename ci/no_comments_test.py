#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
import unittest

import no_comments as nc


def found(path, text):
    return [text[s:e] for s, e in nc.offences(path, text)]


class Cpp(unittest.TestCase):
    def test_line_and_block_comments_found(self):
        text = "/// item\nvoid f() {} // tail\n/* a\n b */\nint g;\n"
        self.assertEqual(found("a.cpp", text), ["/// item", "// tail", "/* a\n b */"])

    def test_strings_raw_strings_and_digit_separators_hide_nothing(self):
        text = 'auto a = "//"; auto b = R"x(/* ")x"; int n = 1\'000; char c = \'/\'; // yes\n'
        self.assertEqual(found("a.cpp", text), ["// yes"])

    def test_preprocessor_is_code(self):
        self.assertEqual(found("a.h", "#pragma once\n#include <QString>\n"), [])

    def test_header_spdx_and_copyright_kept(self):
        text = ("// SPDX-License-Identifier: MPL-2.0\n// Copyright (c) 2026 salama contributors\n"
                "// Copyright (c) 2013 - 2021 Jolla Ltd.: sailfish-browser apps/storage/dbworker.cpp,\n"
                "// apps/history/persistenttabmodel.cpp\n#pragma once\n")
        self.assertEqual(found("a.h", text), [])

    def test_copyright_only_in_header(self):
        text = "// SPDX-License-Identifier: MPL-2.0\nint a;\n// Copyright (c) 2026 salama contributors\n"
        self.assertEqual(found("a.h", text), ["// Copyright (c) 2026 salama contributors"])

    def test_header_block_starts_with_spdx(self):
        text = "// Copyright (c) 2026 salama contributors\n// Copyright (c) 2013 Jolla Ltd.: x/y.cpp\n"
        self.assertEqual(found("a.h", text), text.splitlines())

    def test_header_block_ends_at_first_plain_comment(self):
        text = "// SPDX-License-Identifier: MPL-2.0\n// Says what.\n// apps/x.cpp\n"
        self.assertEqual(found("a.h", text), ["// Says what.", "// apps/x.cpp"])

    def test_spdx_only_on_first_line(self):
        text = "// SPDX-License-Identifier: MPL-2.0\n// SPDX-License-Identifier: MIT\n"
        self.assertEqual(found("a.cpp", text), ["// SPDX-License-Identifier: MIT"])

    def test_nosonar_with_rule_kept_explained_one_found(self):
        text = "a(); // NOSONAR\nb(); // NOSONAR(cpp:S3642)\nc(); // NOSONAR(cpp:S3642) why\n"
        self.assertEqual(found("a.h", text), ["// NOSONAR(cpp:S3642) why"])

    def test_translator_comment_kept(self):
        text = '//: Menu entry\nQString s = tr("Copy"); // why\n'
        self.assertEqual(found("a.cpp", text), ["// why"])


class Qml(unittest.TestCase):
    def test_translator_comment_kept(self):
        text = 'Label {\n    //: Menu entry\n    text: qsTr("Copy") // why\n}\n'
        self.assertEqual(found("A.qml", text), ["// why"])

    def test_regex_literal_is_no_comment(self):
        text = 'var x = s.replace(/\\/+$/, "")\nvar y = a / b // half\nvar z = /[/]/.test(s)\n'
        self.assertEqual(found("a.js", text), ["// half"])
        self.assertEqual(found("a.js", "var r = s.split(/\\/\\//)\n"), [])

    def test_escaped_quote_stays_in_string(self):
        self.assertEqual(found("a.js", 'var s = "a\\" // no"; // yes\n'), ["// yes"])

    def test_single_quotes_are_strings_in_js(self):
        self.assertEqual(found("a.js", "var u = 'http://x'\n"), [])


class Css(unittest.TestCase):
    def test_block_comments_only(self):
        text = "a { background: url(http://x/y.png); } /* why */\n"
        self.assertEqual(found("a.css", text), ["/* why */"])


class Hash(unittest.TestCase):
    def test_shell(self):
        text = '#!/bin/sh\n# SPDX-License-Identifier: MPL-2.0\necho "a # b" $# ${#x} ${y#z} # tail\n# full\n'
        self.assertEqual(found("a.sh", text), ["# tail", "# full"])

    def test_shellcheck_directive_kept_reason_found(self):
        text = "# shellcheck source=ci/x.sh\n# shellcheck disable=SC2016,SC2317\n# shellcheck disable=SC2016 # why\n"
        self.assertEqual(found("a.sh", text), ["# shellcheck disable=SC2016 # why"])

    def test_shellcheck_directive_is_shell_only(self):
        self.assertEqual(found("w.yml", "# shellcheck disable=SC2016\n"), ["# shellcheck disable=SC2016"])

    def test_shell_escaped_quote(self):
        self.assertEqual(found("a.sh", "echo \\' # x\n"), ["# x"])

    def test_shell_heredoc_body_is_data(self):
        text = "cat <<EOF\na\n# not a comment\nEOF\n# comment\n"
        self.assertEqual(found("a.sh", text), ["# comment"])

    def test_shebang_only_on_first_line(self):
        self.assertEqual(found("a.sh", "echo\n#!/bin/sh\n"), ["#!/bin/sh"])

    def test_yaml(self):
        text = 'a: "x # y"\nb: c#d\nuses: x@abc # v1\n'
        self.assertEqual(found("w.yml", text), ["# v1"])
        self.assertEqual(found(".clang-tidy", "# top\nChecks: '-*'\n"), ["# top"])

    def test_cmake(self):
        text = 'set(A "x # y") # tail\n# full\nset(B "a\\" # b")\n'
        self.assertEqual(found("CMakeLists.txt", text), ["# tail", "# full"])
        self.assertEqual(found("tests/split-test.cmake", "# x\n"), ["# x"])

    def test_makefile(self):
        self.assertEqual(found("Makefile", "a:\n\techo $$# x\n# note\n"), ["# note"])

    def test_full_line_formats(self):
        self.assertEqual(found("x.spec", "Name: a\n# note\nURL: b#c\n"), ["# note"])
        self.assertEqual(found("qmldir", "# note\nmodule A\n"), ["# note"])

    def test_xml(self):
        self.assertEqual(found("a.qrc", "<RCC>\n<!-- why -->\n<qresource/>\n</RCC>\n"), ["<!-- why -->"])

    def test_python_comments_and_docstrings(self):
        text = '"""Module."""\ndef f():\n    """Doc."""\n    return "# no"  # yes\n'
        self.assertEqual(found("a.py", text), ['"""Module."""', '"""Doc."""', "# yes"])


class Strip(unittest.TestCase):
    def test_comment_lines_go_without_leaving_gaps(self):
        text = "void a() {\n    // why\n    b();\n}\n\n// about c\n\nvoid c() {} // tail\n"
        self.assertEqual(nc.strip("a.cpp", text), "void a() {\n    b();\n}\n\nvoid c() {}\n")

    def test_no_blank_line_left_at_block_edges(self):
        self.assertEqual(nc.strip("a.cpp", "void a() {\n    // x\n\n    b();\n}\n"), "void a() {\n    b();\n}\n")
        self.assertEqual(nc.strip("a.cpp", "void a() {\n    b();\n\n    // x\n}\n"), "void a() {\n    b();\n}\n")

    def test_blank_lines_away_from_comments_stay(self):
        self.assertEqual(nc.strip("a.cpp", "void a() {\n\n    b(); // x\n}\n"), "void a() {\n\n    b();\n}\n")

    def test_trailing_blank_lines_collapse(self):
        self.assertEqual(nc.strip("a.cpp", "x(); // c\n\n\n"), "x();\n")

    def test_block_comment_with_code_after_it(self):
        self.assertEqual(nc.strip("a.cpp", "x(/* one */);\n/* two\n   lines */ y();\n"), "x();\n y();\n")

    def test_header_line_keeps_only_spdx(self):
        text = "// SPDX-License-Identifier: MPL-2.0 Says what.\n// More.\nimport QtQuick 2.6\n"
        self.assertEqual(nc.strip("A.qml", text), "// SPDX-License-Identifier: MPL-2.0\nimport QtQuick 2.6\n")

    def test_markers_keep_tool_part_only(self):
        self.assertEqual(nc.strip("a.h", "enum E // NOSONAR(cpp:S3642) why\n"), "enum E // NOSONAR(cpp:S3642)\n")
        self.assertEqual(nc.strip("a.sh", "# shellcheck disable=SC2016 # why\nx\n"), "# shellcheck disable=SC2016\nx\n")

    def test_python_sole_docstring_becomes_pass(self):
        self.assertEqual(nc.strip("a.py", 'def f():\n    """Doc."""\n'), "def f():\n    pass\n")

    def test_stripped_text_passes_check(self):
        text = "// SPDX-License-Identifier: MPL-2.0\n/// doc\nvoid f() {\n    // x\n}\n"
        self.assertEqual(found("a.cpp", nc.strip("a.cpp", text)), [])


class Scope(unittest.TestCase):
    def test_third_party_and_upstream_copies_excluded(self):
        paths = list(nc.tracked())
        self.assertIn("Makefile", paths)
        self.assertIn("CMakeLists.txt", paths)
        self.assertIn("qml/harbour-salama.qml", paths)
        self.assertIn("src/main.cpp", paths)
        self.assertFalse([p for p in paths if p.startswith(("third_party/", "ci/harbour/", "docs/"))])
        self.assertIn("ci/packaging-lint.sh", paths)
        self.assertNotIn("src/reader/reader.css", paths)

    def test_unknown_formats_unchecked(self):
        self.assertIsNone(nc.language("docs/BUILDING.md"))
        self.assertIsNone(nc.language("a.json"))
        self.assertIsNone(nc.language("ci/sdk-images"))
        self.assertIsNone(nc.language("ci/harbour/waivers.conf"))


if __name__ == "__main__":
    unittest.main()
