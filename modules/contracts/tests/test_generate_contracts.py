import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
GENERATOR = ROOT / "tools" / "generate_contracts.py"
SCHEMAS = ROOT / "specs" / "schemas"


def schema(title, field, **extra):
    return {
        "$schema": "http://json-schema.org/draft-07/schema#",
        "title": title,
        "type": "object",
        "properties": {"item": {"$ref": "#/definitions/Item"}},
        "required": ["item"],
        "additionalProperties": False,
        "definitions": {
            "Item": {
                "type": "object",
                "properties": {field: {"type": "string", **extra}},
                "required": [field],
                "additionalProperties": False,
            }
        },
    }


class GenerateContractsTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.directory = Path(directory.name)
        self.header = self.directory / "Formats.hpp"
        self.source = self.directory / "Formats.cpp"

    def generate(self, *paths):
        command = [sys.executable, "-B", GENERATOR, "--header", self.header, "--source", self.source, *paths]
        return subprocess.run(command, capture_output=True, text=True, check=False)

    def generate_from(self, *schemas):
        paths = []
        for index, content in enumerate(schemas):
            path = self.directory / f"schema{index}.json"
            path.write_text(json.dumps(content))
            paths.append(path)
        return self.generate(*paths)

    def test_project_schemas_generate_both_files(self):
        result = self.generate(*sorted(SCHEMAS.glob("*.json")))

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue(self.header.is_file())
        self.assertTrue(self.source.is_file())

    def test_unsupported_keyword_fails_and_is_named(self):
        result = self.generate_from(schema("First", "name", maxLength=8))

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("maxLength", result.stderr)
        self.assertFalse(self.header.exists())

    def test_unsupported_string_format_fails_and_is_named(self):
        result = self.generate_from(schema("First", "name", format="email"))

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("email", result.stderr)

    def test_enumeration_of_texts_lists_its_choices(self):
        result = self.generate_from(schema("First", "slope", enum=["rising", "falling"]))

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('{"rising", "falling"}', self.source.read_text())

    def test_enumeration_of_texts_with_a_number_fails(self):
        result = self.generate_from(schema("First", "slope", enum=["rising", 2]))

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("slope", result.stderr)

    def test_equal_definitions_generate_one_struct(self):
        result = self.generate_from(schema("First", "name"), schema("Second", "name"))

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue(self.header.is_file())
        self.assertEqual(self.header.read_text().count("struct Item {"), 1)

    def test_different_definitions_with_the_same_name_fail(self):
        result = self.generate_from(schema("First", "name"), schema("Second", "label"))

        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Item", result.stderr)


if __name__ == "__main__":
    unittest.main()
