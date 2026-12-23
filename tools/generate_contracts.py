#!/usr/bin/env python3
import argparse
import json
import sys
from dataclasses import dataclass
from pathlib import Path

DRAFT = "http://json-schema.org/draft-07/schema#"
REFERENCE_PREFIX = "#/definitions/"
ROOT_KEYWORDS = {"$schema", "title", "definitions"}

HEADER_START = """#pragma once

#include <zener/contracts/InvalidFormat.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace zener::contracts {
"""

SOURCE_START = """#include <zener/contracts/Formats.hpp>

#include "JsonFormat.hpp"

namespace zener::contracts {

namespace {

using namespace format;
"""


class SchemaError(Exception):
    pass


@dataclass(frozen=True)
class Kind:
    cpp: str
    read: str
    write: str = "{0}"
    reference: str | None = None


@dataclass(frozen=True)
class Field:
    name: str
    kind: Kind
    required: bool


@dataclass(frozen=True)
class Struct:
    name: str
    tag: str | None
    fields: tuple


@dataclass(frozen=True)
class Union:
    name: str
    alternatives: tuple


SCALARS = {
    "boolean": Kind("bool", "readBoolean"),
    "integer": Kind("std::int64_t", "readInteger"),
    "number": Kind("double", "readNumber"),
    "string": Kind("std::string", "readString"),
}


def check_keywords(node, allowed, where):
    if not isinstance(node, dict):
        raise SchemaError(f"{where}: expected an object")
    unsupported = sorted(set(node) - set(allowed) - {"description"})
    if unsupported:
        raise SchemaError(f"{where}: unsupported keyword {', '.join(unsupported)}")


def check_name(name, where):
    if not (isinstance(name, str) and name.isascii() and name.isidentifier()):
        raise SchemaError(f"{where}: '{name}' is not a valid name")
    return name


def reference_name(node, where):
    if set(node) != {"$ref"}:
        raise SchemaError(f"{where}: $ref does not accept other keywords")
    target = node["$ref"]
    if not isinstance(target, str) or not target.startswith(REFERENCE_PREFIX):
        raise SchemaError(f"{where}: unsupported reference {target}")
    return target.removeprefix(REFERENCE_PREFIX)


def reference_kind(node, where):
    name = reference_name(node, where)
    return Kind(name, f"read{name}", "write({0})", name)


def list_kind(node, where):
    check_keywords(node, {"type", "items"}, where)
    item = kind_of(node.get("items"), f"{where}.items")
    if not item.read.isidentifier() or item.cpp.startswith("std::map"):
        raise SchemaError(f"{where}: unsupported type of items")
    write = "writeList({0}, [](const auto& item) {{ return write(item); }})" if item.reference else "{0}"
    return Kind(f"std::vector<{item.cpp}>", f"readList:{item.read}", write, item.reference)


def map_kind(node, where):
    check_keywords(node, {"type", "additionalProperties"}, where)
    if node.get("additionalProperties") != {"type": "number"}:
        raise SchemaError(f"{where}: only maps of numbers are supported")
    return Kind("std::map<std::string, double>", "readNumberMap")


def integer_kind(node, where):
    check_keywords(node, {"type", "enum"}, where)
    if "enum" not in node:
        return SCALARS["integer"]
    values = node["enum"]
    if not isinstance(values, list) or not values or any(type(value) is not int for value in values):
        raise SchemaError(f"{where}: enum accepts only integers")
    return Kind("std::int64_t", f"readChoice:{{{', '.join(map(str, values))}}}")


def text_choice_kind(node, where):
    check_keywords(node, {"type", "enum"}, where)
    values = node["enum"]
    if not isinstance(values, list) or not values:
        raise SchemaError(f"{where}: enum must be a list of texts")
    return Kind("std::string", f"readTextChoice:{quoted_list([check_name(value, where) for value in values])}")


def string_kind(node, where):
    if "enum" in node:
        return text_choice_kind(node, where)
    check_keywords(node, {"type", "format"}, where)
    if "format" not in node:
        return SCALARS["string"]
    if node["format"] != "uuid":
        raise SchemaError(f"{where}: unsupported format {node['format']}")
    return Kind("std::string", "readUuid")


def kind_of(node, where):
    if isinstance(node, dict) and "$ref" in node:
        return reference_kind(node, where)
    readers = {"array": list_kind, "object": map_kind, "integer": integer_kind, "string": string_kind}
    name = node.get("type") if isinstance(node, dict) else None
    if isinstance(name, str) and name in readers:
        return readers[name](node, where)
    if isinstance(name, str) and name in SCALARS:
        check_keywords(node, {"type"}, where)
        return SCALARS[name]
    if isinstance(node, dict):
        check_keywords(node, {"type"}, where)
    raise SchemaError(f"{where}: unsupported type {name}")


def read_tag(properties, required, where):
    node = properties.get("type")
    if not isinstance(node, dict) or "const" not in node:
        return None
    check_keywords(node, {"const"}, f"{where}.type")
    if "type" not in required:
        raise SchemaError(f"{where}: a constant type must be required")
    return check_name(node["const"], f"{where}.type")


def read_struct(name, node):
    check_keywords(node, {"type", "properties", "required", "additionalProperties"}, name)
    if node.get("type") != "object" or not isinstance(node.get("properties"), dict):
        raise SchemaError(f"{name}: a definition must be an object with properties")
    if node.get("additionalProperties") is not False:
        raise SchemaError(f"{name}: additionalProperties must be false")
    properties = node["properties"]
    required = node.get("required", [])
    if not isinstance(required, list):
        raise SchemaError(f"{name}: required must be a list")
    missing = [field for field in required if field not in properties]
    if missing:
        raise SchemaError(f"{name}: required names unknown fields {missing}")
    tag = read_tag(properties, required, name)
    fields = tuple(
        Field(check_name(field, name), kind_of(content, f"{name}.{field}"), field in required)
        for field, content in properties.items()
        if tag is None or field != "type"
    )
    return Struct(name, tag, fields)


def read_union(name, node):
    check_keywords(node, {"oneOf"}, name)
    alternatives = node["oneOf"]
    if not isinstance(alternatives, list) or not alternatives:
        raise SchemaError(f"{name}: oneOf must be a list of references")
    for alternative in alternatives:
        check_keywords(alternative, {"$ref"}, f"{name}.oneOf")
    return Union(name, tuple(reference_name(alternative, f"{name}.oneOf") for alternative in alternatives))


def dependencies(definition):
    if isinstance(definition, Union):
        return definition.alternatives
    return tuple(field.kind.reference for field in definition.fields if field.kind.reference)


class Formats:
    def __init__(self):
        self.nodes = {}
        self.definitions = {}
        self.roots = []

    def add(self, name, node):
        check_name(name, "definitions")
        if self.nodes.setdefault(name, node) != node:
            raise SchemaError(f"{name}: two schemas define it in a different way")
        if name not in self.definitions:
            is_union = isinstance(node, dict) and "oneOf" in node
            self.definitions[name] = read_union(name, node) if is_union else read_struct(name, node)

    def add_schema(self, schema):
        if not isinstance(schema, dict) or schema.get("$schema") != DRAFT:
            raise SchemaError(f"$schema must be {DRAFT}")
        local = schema.get("definitions", {})
        if not isinstance(local, dict):
            raise SchemaError("definitions must be an object")
        title = check_name(schema.get("title"), "title")
        nodes = {**local, title: {key: value for key, value in schema.items() if key not in ROOT_KEYWORDS}}
        if title in local or title in self.roots:
            raise SchemaError(f"{title}: the title is already in use")
        for name, node in nodes.items():
            self.add(name, node)
        for name in nodes:
            unknown = set(dependencies(self.definitions[name])) - set(local)
            if unknown:
                raise SchemaError(f"{name}: unknown reference {', '.join(sorted(unknown))}")
        self.roots.append(title)

    def check_unions(self):
        tagged = {name for name, item in self.definitions.items() if isinstance(item, Struct) and item.tag}
        used = set()
        for definition in self.definitions.values():
            if isinstance(definition, Union):
                tags = [getattr(self.definitions[name], "tag", None) for name in definition.alternatives]
                if None in tags or len(set(tags)) != len(tags):
                    raise SchemaError(f"{definition.name}: each alternative needs its own constant type")
                used.update(definition.alternatives)
        if tagged - used:
            raise SchemaError(f"{', '.join(sorted(tagged - used))}: const is only supported in a union")

    def ordered(self):
        self.check_unions()
        done = {}

        def visit(name, path):
            if name in path:
                raise SchemaError(f"{name}: recursive definitions are not supported")
            if name not in done:
                for dependency in dependencies(self.definitions[name]):
                    visit(dependency, (*path, name))
                done[name] = self.definitions[name]

        for name in self.definitions:
            visit(name, ())
        return list(done.values())


def declare(definition):
    if isinstance(definition, Union):
        return f"\nusing {definition.name} = std::variant<{', '.join(definition.alternatives)}>;\n"
    lines = [f"\nstruct {definition.name} {{"]
    for field in definition.fields:
        cpp = field.kind.cpp if field.required else f"std::optional<{field.kind.cpp}>"
        lines.append(f"    {cpp} {field.name}{{}};")
    if definition.fields:
        lines.append("")
    lines += [f"    bool operator==(const {definition.name}&) const = default;", "};", ""]
    return "\n".join(lines)


def quoted_list(names):
    return "{" + ", ".join(f'"{name}"' for name in names) + "}"


def read_expression(field):
    reader, _, argument = field.kind.read.partition(":")
    extra = f", {argument}" if argument else ""
    return f'{reader}(source.at("{field.name}"), "{field.name}"{extra})'


def implement_struct(struct):
    required = ["type"] if struct.tag else []
    required += [field.name for field in struct.fields if field.required]
    optional = [field.name for field in struct.fields if not field.required]
    reading = []
    writing = []
    for field in struct.fields:
        assignment = f"value.{field.name} = {read_expression(field)};"
        member = f"value.{field.name}" if field.required else f"*value.{field.name}"
        output = f'object["{field.name}"] = {field.kind.write.format(member)};'
        if field.required:
            reading.append(f"    {assignment}")
            writing.append(f"    {output}")
        else:
            reading += [f'    if (source.contains("{field.name}")) {{', f"        {assignment}", "    }"]
            writing += [f"    if (value.{field.name}) {{", f"        {output}", "    }"]
    parameter = " value" if struct.fields else ""
    tag = [f'    object["type"] = "{struct.tag}";'] if struct.tag else []
    return "\n".join([
        "",
        f"{struct.name} read{struct.name}(const json& source, const std::string& field)",
        "{",
        f"    requireFields(source, field, {quoted_list(required)}, {quoted_list(optional)});",
        f"    {struct.name} value;",
        *reading,
        "    return value;",
        "}",
        "",
        f"json write(const {struct.name}&{parameter})",
        "{",
        "    auto object = json::object();",
        *tag,
        *writing,
        "    return object;",
        "}",
        "",
    ])


def implement_union(union, tags):
    choices = []
    for name in union.alternatives:
        choices += [f'    if (type == "{tags[name]}") {{', f"        return read{name}(source, field);", "    }"]
    return "\n".join([
        "",
        f"{union.name} read{union.name}(const json& source, const std::string& field)",
        "{",
        "    const auto type = readType(source, field);",
        *choices,
        """    throw InvalidFormat("'" + type + "' is not a type of " + field);""",
        "}",
        "",
        f"json write(const {union.name}& value)",
        "{",
        "    return std::visit([](const auto& alternative) { return write(alternative); }, value);",
        "}",
        "",
    ])


def signatures(name, is_union):
    result = [f"std::string toJson(const {name}& value)", f"{name} read{name}(std::string_view text)"]
    if is_union:
        result.append(f"std::vector<{name}> read{name}s(std::string_view text)")
    return result


def implement_interface(name, is_union):
    bodies = [
        [
            "    const auto document = write(value);",
            f'    read{name}(document, "{name}");',
            "    return print(document);",
        ],
        [f'    return read{name}(parse(text), "{name}");'],
        [
            f"    return readList(parse(text), \"{name}s\", [](const json& item, const std::string&) {{",
            f'        return read{name}(item, "{name}");',
            "    });",
        ],
    ]
    pairs = zip(signatures(name, is_union), bodies)
    return "".join("\n".join(["", signature, "{", *body, "}", ""]) for signature, body in pairs)


def render(formats):
    definitions = formats.ordered()
    unions = {item.name for item in definitions if isinstance(item, Union)}
    tags = {item.name: item.tag for item in definitions if isinstance(item, Struct)}
    header = HEADER_START + "".join(map(declare, definitions))
    source = SOURCE_START
    for item in definitions:
        source += implement_union(item, tags) if isinstance(item, Union) else implement_struct(item)
    source += "\n}\n"
    for name in formats.roots:
        header += "\n" + "".join(f"{signature};\n" for signature in signatures(name, name in unions))
        source += implement_interface(name, name in unions)
    return header + "\n}\n", source + "\n}\n"


def write_file(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description="Generate the C++ contracts from their JSON Schemas.")
    parser.add_argument("--header", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("schemas", type=Path, nargs="+")
    arguments = parser.parse_args()

    formats = Formats()
    for path in arguments.schemas:
        try:
            formats.add_schema(json.loads(path.read_text(encoding="utf-8")))
        except (OSError, ValueError, SchemaError) as error:
            print(f"{path}: {error}", file=sys.stderr)
            return 1
    try:
        header, source = render(formats)
    except SchemaError as error:
        print(error, file=sys.stderr)
        return 1
    write_file(arguments.header, header)
    write_file(arguments.source, source)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
