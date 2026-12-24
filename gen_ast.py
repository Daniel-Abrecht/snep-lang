#!/usr/bin/env python3

import re
import sys
import json
import os.path
from functools import reduce

re_ast_node = re.compile(f'(abstract[ \t\n]*)?struct[ \t\n]*([a-zA-Z_][a-zA-Z_0-9]*)[ \t\n]*\\{{');
re_ast_section = re.compile(f'^BEGIN AST\n.*?\nEND AST\n', re.DOTALL | re.MULTILINE)
re_block_delimiters = re.compile('[{};]');
re_field = re.compile('(related[ \t\n]+)?(?:(dpa_u_list|MAP)\\(([^)]*)\\)|((?:struct )?[a-zA-Z_][a-zA-Z_0-9]*\\*?))[ \t\n]*([a-zA-Z_][a-zA-Z_0-9]*)[ \t\n]*(?:\\[([^\\]]*)\\])?$');
re_comment = re.compile('(?://|#)[^\n]*|/\\*.*?\\*/', re.DOTALL)

def parse_ast_header(content):
  content = re_comment.sub('', content)
  content = re_ast_section.search(content)[0]
  structs = dict()
  pos=0
  while True:
    match = re_ast_node.search(content, pos)
    if not match:
      break
    pos = match.end()
    modifier, name = match.groups()
    modifier = modifier.split() if modifier else []
    last = pos
    fields = {}
    stack = []
    it_delim = re_block_delimiters.finditer(content, pos)
    for m_delim in it_delim:
      delim = m_delim.group()
      if delim == '{':
        stack.append(fields)
        fields = {}
      elif delim == '}':
        if len(stack) == 0:
          break
        up = stack.pop()
        last = m_delim.end()
        m_delim = next(it_delim)
        end = m_delim.end()
        assert(m_delim.group() == ';')
        fname = content[last:end-1].strip()
        for ffname, field in fields.items():
          up[fname+'.'+ffname] = field
        fields = up
      else:
        end = m_delim.end()
        entry = content[last:end-1].strip()
        last = end
        parts = re_field.search(entry)
        if not parts:
          continue
        parts = parts.groups()
        is_struct = False
        is_related = parts[0] != None
        is_list = parts[1] == 'dpa_u_list'
        is_map = parts[1] == 'MAP'
        typ = parts[2] or parts[3]
        key_typ = None
        if is_map:
          key_typ, typ = typ.split(',')
          key_typ = key_typ.strip()
        typ = typ.strip()
        if typ.startswith('struct '):
          is_struct = True
          typ = typ[7:]
        fname = parts[4]
        count = int(parts[5] or 1)
        if not typ.startswith(type_prefix):
          if is_struct and typ in structs and not is_list and not is_map:
            for bfname in ([fname] if parts[5] is None else [f"{fname}[{i}]" for i in range(0, count)]):
              struct = structs[typ]
              for ffname, field in struct["fields"].items():
                fields[f"{bfname}.{ffname}"] = field
          continue
        typ = typ[len(type_prefix):]
        fields[fname] = {
          "name": fname,
          "is_map": is_map,
          "is_list": is_list,
          "is_related": is_related,
          "type": typ,
          "key_type": key_typ,
          "count": count,
        }
    structs[name] = {
      "kind": 'ast_node',
      "is_abstract": 'abstract' in modifier,
      "name": name,
      "fields": fields,
      "super": None,
      "derived": [],
    }
    pos = last
  nodes = dict()
  for k,v in structs.items():
    if k.startswith(type_prefix):
      k = k[len(type_prefix):]
      v = {**v}
      v["name"] = k
      nodes[k] = v
  for t in nodes.values():
    for k, f in [*t['fields'].items()]:
      typ = f["type"]
      isptr = typ[-1] == '*'
      if isptr:
        typ = typ[:-1].strip()
      if typ not in nodes:
        del t['fields'][k]
        continue
      if not isptr:
        if t['super']:
          raise Exception("Multiple inheritance not implemented")
        t['super'] = t['fields'][k]
        del t['fields'][k]
        nodes[typ]['derived'].append(t['name'])
    if not t['super'] and t['name'] != 'AST':
      raise Exception(type_prefix+t['name']+": All AST node types must ultimately be derived from the `AST` node type");
  return nodes

def ast_walk_types(node_types, t='AST', edge=False):
  current = node_types[t]
  yield current
  for t in current['derived']:
    yield from ast_walk_types(node_types, t, edge)
  if edge:
    yield {"kind": 'end', "value": current}

def get_fields(node_types, typ):
  prefix = ''
  result = []
  while True:
    fields = {}
    for k,f in typ['fields'].items():
      fields[prefix+k] = f
    result.append(fields)
    if not typ['super']:
      break
    prefix += typ['super']['name'] + '.'
    typ = node_types[typ['super']['type']]
  result = reversed(result)
  result = reduce(lambda a, b: a | b, result)
  return result

type_prefix = "AST_"

warning_generated = """\
// DO NOT CHANGE! This is a generated file, changes will be overwritten. Change ast.h.in or gen_ast.py instead.
"""

if __name__ == '__main__':
  basedir = os.path.dirname(__file__)
  with open(os.path.join(basedir, "include/ast.h.in"), 'r', encoding='utf-8') as f:
    content = f.read()
  node_types = parse_ast_header(content)

  begin_ast = '// <AST_BEGIN>\n\n'
  begin_ast += 'enum AST_node_type {\n'
  i = 0
  for typ in ast_walk_types(node_types, 'AST', True):
    if typ['kind'] == 'end':
      typ = typ['value']
      begin_ast += f'  AST_E_{typ['name']} = {i-1},\n'
    else:
      begin_ast += f'  AST_S_{typ['name']} = {i},\n'
      if typ['kind'] == 'ast_node' and not typ['is_abstract']:
        begin_ast += f'  AST_T_{typ['name']} = {i},\n'
        i += 1
  begin_ast += '};\n'

  for typ in ast_walk_types(node_types, 'AST'):
    begin_ast += f'typedef struct {type_prefix}{typ['name']} {type_prefix}{typ['name']};\n'
  begin_ast += '\n// </AST_BEGIN>\n'

  end_ast = '// <AST_END>\n\n'
  for typ in node_types.values():
    if not typ["super"]:
      continue
    end_ast += f'static_assert(offsetof({type_prefix}{typ['name']}, {typ['super']['name']}) == 0, "{type_prefix}{typ['name']}::{typ['super']['name']} must be the first member!");\n'
  # end_ast += '\n'
  # for typ in node_types.values():
  #   if typ['kind'] == 'ast_node' and not typ['is_abstract']:
  #     end_ast += f'extern dpa_u_weak void {type_prefix}{typ['name']}__init({type_prefix}{typ['name']}* ast);\n'
  end_ast += '\n// </AST_END>\n'

  c_source = warning_generated
  c_source += f'#include <ast.h>\n\n'
  c_source += f'const struct AST_M_type ast_type_meta[] = {{\n'
  for typ in node_types.values():
    if typ['kind'] == 'ast_node' and not typ['is_abstract']:
      c_source += f'  [AST_T_{typ['name']}] = {{\n'
      fields = get_fields(node_types, typ)
      c_source += f'    .name = {json.dumps(typ['name'])},\n'
      if len(fields):
        c_source += f'    .children = (const struct AST_M_field[]){{\n'
        for member,f in fields.items():
          ctyp = 'E_AST_M_member'
          if f['is_list']:
            ctyp = 'E_AST_M_list'
          elif f['is_map']:
            ctyp = f"MAP_TYPE({f['key_type']})"
          c_source += f'      {{\n'
          c_source += f'        .name = "{member}",\n'
          c_source += f'        .offset = offsetof({type_prefix}{typ['name']}, {member}),\n'
          c_source += f'        .count = {f['count']},\n'
          c_source += f'        .type = {ctyp},\n'
          c_source += f'        .is_child = {1-f['is_related']},\n'
          c_source += f'      }},\n'
        c_source += f'    }},\n'
        c_source += f'    .children_count = {len(fields)},\n'
      c_source += f'    .size = sizeof({type_prefix}{typ['name']}),\n'
      # c_source += f'    .init = (void(*)(AST_AST*)){type_prefix}{typ['name']}__init,\n'
      c_source += f'  }},\n'
  c_source += f'}};\n'

  header_source = (warning_generated + content) \
                    .replace("BEGIN AST", begin_ast) \
                    .replace("END AST", end_ast)

  with open(os.path.join(basedir, "include/ast.h"), 'w', encoding='utf-8') as f:
    f.write(header_source)
  with open(os.path.join(basedir, "src/gen/ast.c"), 'w', encoding='utf-8') as f:
    f.write(c_source)
