// DO NOT CHANGE! This is a generated file, changes will be overwritten. Change ast.h.in or gen_ast.py instead.
#ifndef AST_H
#define AST_H


#include <stddef.h>
#include <stdbool.h>
#include <gmp.h>
#include <dpa/utils/list.h>
#include <dpa/utils/map.h>
#include <dpa/utils/bo.h>

#define abstract
#define related

#define AST_is(VALUE, TYPE) ((VALUE) >= AST_S_##TYPE && (VALUE) <= AST_E_##TYPE)

enum AST_M_field_type {
  E_AST_M_member = 1,
  E_AST_M_list,
  E_AST_M_map_string,
  E_AST_M_map_pointer,
  E_AST_M_map_uc,
  E_AST_M_map_us,
  E_AST_M_map_u,
  E_AST_M_map_lu,
  E_AST_M_map_llu,
  E_AST_M_map_start = E_AST_M_map_string,
  E_AST_M_map_end = E_AST_M_map_llu,
};

// TODO: add something like this to the utility library
#define MAP(KT, VT) dpa_u_typeof(_Generic((KT){0}, \
    dpa_u_a_bo_unique_t: (dpa_u_map_string_t){0}, \
    void*: (dpa_u_map_pointer_t){0}, \
    unsigned char: (dpa_u_map_uc_t){0}, \
    unsigned short: (dpa_u_map_us_t){0}, \
    unsigned: (dpa_u_map_u_t){0}, \
    long unsigned: (dpa_u_map_lu_t){0}, \
    long long unsigned: (dpa_u_map_llu_t){0} \
  ))

#define MAP_TYPE(KT) _Generic((KT){0}, \
    dpa_u_a_bo_unique_t: E_AST_M_map_string, \
    void*: E_AST_M_map_pointer, \
    unsigned char: E_AST_M_map_uc, \
    unsigned short: E_AST_M_map_us, \
    unsigned: E_AST_M_map_u, \
    long unsigned: E_AST_M_map_lu, \
    long long unsigned: E_AST_M_map_llu \
  )

typedef struct AST_M_field AST_M_field;
typedef struct AST_M_type AST_M_type;
typedef struct AST_IT AST_IT;
typedef struct AST_AST AST_AST;

struct AST_M_field {
  const char* name;
  int offset;
  int count;
  enum AST_M_field_type type : 8; 
  unsigned is_child;
};

struct AST_M_type {
  const char* name;
  const struct AST_M_field* children;
  int children_count;
  int size; // sizeof(AST_*)
  // void(*init)(AST_AST* ast);
};


// <AST_BEGIN>

enum AST_node_type {
  AST_S_AST = 0,
  AST_S_statement = 0,
  AST_S_statement_expression = 0,
  AST_T_statement_expression = 0,
  AST_E_statement_expression = 0,
  AST_S_declaration = 1,
  AST_T_declaration = 1,
  AST_E_declaration = 1,
  AST_E_statement = 1,
  AST_S_block = 2,
  AST_S_block_declarative = 2,
  AST_S_block_unknown = 2,
  AST_T_block_unknown = 2,
  AST_E_block_unknown = 2,
  AST_S_block_module = 3,
  AST_T_block_module = 3,
  AST_E_block_module = 3,
  AST_S_block_code = 4,
  AST_T_block_code = 4,
  AST_E_block_code = 4,
  AST_S_block_struct_type = 5,
  AST_T_block_struct_type = 5,
  AST_E_block_struct_type = 5,
  AST_S_block_struct_value = 6,
  AST_T_block_struct_value = 6,
  AST_E_block_struct_value = 6,
  AST_E_block_declarative = 6,
  AST_S_block_dataflow = 7,
  AST_T_block_dataflow = 7,
  AST_E_block_dataflow = 7,
  AST_E_block = 7,
  AST_S_expression = 8,
  AST_S_named_constant = 8,
  AST_T_named_constant = 8,
  AST_E_named_constant = 8,
  AST_S_struct_type = 9,
  AST_T_struct_type = 9,
  AST_E_struct_type = 9,
  AST_S_struct_value = 10,
  AST_T_struct_value = 10,
  AST_E_struct_value = 10,
  AST_S_string_value = 11,
  AST_T_string_value = 11,
  AST_E_string_value = 11,
  AST_S_integer_value = 12,
  AST_T_integer_value = 12,
  AST_E_integer_value = 12,
  AST_S_classifier = 13,
  AST_T_classifier = 13,
  AST_E_classifier = 13,
  AST_S_entity_unknown = 14,
  AST_T_entity_unknown = 14,
  AST_E_entity_unknown = 14,
  AST_S_incomplete_block = 15,
  AST_T_incomplete_block = 15,
  AST_E_incomplete_block = 15,
  AST_S_operator = 16,
  AST_S_operator_unary = 16,
  AST_S_op_function = 16,
  AST_T_op_function = 16,
  AST_E_op_function = 16,
  AST_S_op_copy = 17,
  AST_T_op_copy = 17,
  AST_E_op_copy = 17,
  AST_S_op_deref = 18,
  AST_T_op_deref = 18,
  AST_E_op_deref = 18,
  AST_S_op_ref = 19,
  AST_T_op_ref = 19,
  AST_E_op_ref = 19,
  AST_S_op_meta = 20,
  AST_T_op_meta = 20,
  AST_E_op_meta = 20,
  AST_S_op_negate = 21,
  AST_T_op_negate = 21,
  AST_E_op_negate = 21,
  AST_S_op_invert = 22,
  AST_T_op_invert = 22,
  AST_E_op_invert = 22,
  AST_S_op_not = 23,
  AST_T_op_not = 23,
  AST_E_op_not = 23,
  AST_S_incomplete_member_or_deref_cast = 24,
  AST_T_incomplete_member_or_deref_cast = 24,
  AST_E_incomplete_member_or_deref_cast = 24,
  AST_S_op_nothing = 25,
  AST_T_op_nothing = 25,
  AST_E_op_nothing = 25,
  AST_E_operator_unary = 25,
  AST_S_operator_binary = 26,
  AST_T_operator_binary = 26,
  AST_S_op_member = 27,
  AST_T_op_member = 27,
  AST_E_op_member = 27,
  AST_S_op_cast = 28,
  AST_T_op_cast = 28,
  AST_E_op_cast = 28,
  AST_S_op_function_call = 29,
  AST_T_op_function_call = 29,
  AST_E_op_function_call = 29,
  AST_S_op_assignment = 30,
  AST_S_op_assignment_normal = 30,
  AST_T_op_assignment_normal = 30,
  AST_E_op_assignment_normal = 30,
  AST_S_op_assignment_inline = 31,
  AST_T_op_assignment_inline = 31,
  AST_E_op_assignment_inline = 31,
  AST_E_op_assignment = 31,
  AST_S_op_subscript = 32,
  AST_T_op_subscript = 32,
  AST_E_op_subscript = 32,
  AST_S_op_minus = 33,
  AST_T_op_minus = 33,
  AST_E_op_minus = 33,
  AST_S_op_plus = 34,
  AST_T_op_plus = 34,
  AST_E_op_plus = 34,
  AST_S_op_multiply = 35,
  AST_T_op_multiply = 35,
  AST_E_op_multiply = 35,
  AST_S_op_divide = 36,
  AST_T_op_divide = 36,
  AST_E_op_divide = 36,
  AST_S_op_reminder = 37,
  AST_T_op_reminder = 37,
  AST_E_op_reminder = 37,
  AST_S_op_divide_reminder = 38,
  AST_T_op_divide_reminder = 38,
  AST_E_op_divide_reminder = 38,
  AST_S_op_power = 39,
  AST_T_op_power = 39,
  AST_E_op_power = 39,
  AST_S_op_bitshift_left = 40,
  AST_T_op_bitshift_left = 40,
  AST_E_op_bitshift_left = 40,
  AST_S_op_bitshift_right = 41,
  AST_T_op_bitshift_right = 41,
  AST_E_op_bitshift_right = 41,
  AST_S_op_binary_and = 42,
  AST_T_op_binary_and = 42,
  AST_E_op_binary_and = 42,
  AST_S_op_binary_or = 43,
  AST_T_op_binary_or = 43,
  AST_E_op_binary_or = 43,
  AST_S_op_binary_xor = 44,
  AST_T_op_binary_xor = 44,
  AST_E_op_binary_xor = 44,
  AST_S_op_logic_and = 45,
  AST_T_op_logic_and = 45,
  AST_E_op_logic_and = 45,
  AST_S_op_logic_or = 46,
  AST_T_op_logic_or = 46,
  AST_E_op_logic_or = 46,
  AST_S_op_equal = 47,
  AST_T_op_equal = 47,
  AST_E_op_equal = 47,
  AST_S_op_not_equal = 48,
  AST_T_op_not_equal = 48,
  AST_E_op_not_equal = 48,
  AST_S_op_less_than = 49,
  AST_T_op_less_than = 49,
  AST_E_op_less_than = 49,
  AST_S_op_less_than_equal = 50,
  AST_T_op_less_than_equal = 50,
  AST_E_op_less_than_equal = 50,
  AST_S_op_greater_than = 51,
  AST_T_op_greater_than = 51,
  AST_E_op_greater_than = 51,
  AST_S_op_greater_than_equal = 52,
  AST_T_op_greater_than_equal = 52,
  AST_E_op_greater_than_equal = 52,
  AST_S_op_function_type = 53,
  AST_T_op_function_type = 53,
  AST_E_op_function_type = 53,
  AST_S_incomplete_op_less_than_equal_or_function_type = 54,
  AST_T_incomplete_op_less_than_equal_or_function_type = 54,
  AST_E_incomplete_op_less_than_equal_or_function_type = 54,
  AST_E_operator_binary = 54,
  AST_S_incomplete_expression_application = 55,
  AST_T_incomplete_expression_application = 55,
  AST_E_incomplete_expression_application = 55,
  AST_E_operator = 55,
  AST_S_expr_terminator = 56,
  AST_T_expr_terminator = 56,
  AST_E_expr_terminator = 56,
  AST_E_expression = 56,
  AST_E_AST = 56,
};
typedef struct AST_AST AST_AST;
typedef struct AST_statement AST_statement;
typedef struct AST_statement_expression AST_statement_expression;
typedef struct AST_declaration AST_declaration;
typedef struct AST_block AST_block;
typedef struct AST_block_declarative AST_block_declarative;
typedef struct AST_block_unknown AST_block_unknown;
typedef struct AST_block_module AST_block_module;
typedef struct AST_block_code AST_block_code;
typedef struct AST_block_struct_type AST_block_struct_type;
typedef struct AST_block_struct_value AST_block_struct_value;
typedef struct AST_block_dataflow AST_block_dataflow;
typedef struct AST_expression AST_expression;
typedef struct AST_named_constant AST_named_constant;
typedef struct AST_struct_type AST_struct_type;
typedef struct AST_struct_value AST_struct_value;
typedef struct AST_string_value AST_string_value;
typedef struct AST_integer_value AST_integer_value;
typedef struct AST_classifier AST_classifier;
typedef struct AST_entity_unknown AST_entity_unknown;
typedef struct AST_incomplete_block AST_incomplete_block;
typedef struct AST_operator AST_operator;
typedef struct AST_operator_unary AST_operator_unary;
typedef struct AST_op_function AST_op_function;
typedef struct AST_op_copy AST_op_copy;
typedef struct AST_op_deref AST_op_deref;
typedef struct AST_op_ref AST_op_ref;
typedef struct AST_op_meta AST_op_meta;
typedef struct AST_op_negate AST_op_negate;
typedef struct AST_op_invert AST_op_invert;
typedef struct AST_op_not AST_op_not;
typedef struct AST_incomplete_member_or_deref_cast AST_incomplete_member_or_deref_cast;
typedef struct AST_op_nothing AST_op_nothing;
typedef struct AST_operator_binary AST_operator_binary;
typedef struct AST_op_member AST_op_member;
typedef struct AST_op_cast AST_op_cast;
typedef struct AST_op_function_call AST_op_function_call;
typedef struct AST_op_assignment AST_op_assignment;
typedef struct AST_op_assignment_normal AST_op_assignment_normal;
typedef struct AST_op_assignment_inline AST_op_assignment_inline;
typedef struct AST_op_subscript AST_op_subscript;
typedef struct AST_op_minus AST_op_minus;
typedef struct AST_op_plus AST_op_plus;
typedef struct AST_op_multiply AST_op_multiply;
typedef struct AST_op_divide AST_op_divide;
typedef struct AST_op_reminder AST_op_reminder;
typedef struct AST_op_divide_reminder AST_op_divide_reminder;
typedef struct AST_op_power AST_op_power;
typedef struct AST_op_bitshift_left AST_op_bitshift_left;
typedef struct AST_op_bitshift_right AST_op_bitshift_right;
typedef struct AST_op_binary_and AST_op_binary_and;
typedef struct AST_op_binary_or AST_op_binary_or;
typedef struct AST_op_binary_xor AST_op_binary_xor;
typedef struct AST_op_logic_and AST_op_logic_and;
typedef struct AST_op_logic_or AST_op_logic_or;
typedef struct AST_op_equal AST_op_equal;
typedef struct AST_op_not_equal AST_op_not_equal;
typedef struct AST_op_less_than AST_op_less_than;
typedef struct AST_op_less_than_equal AST_op_less_than_equal;
typedef struct AST_op_greater_than AST_op_greater_than;
typedef struct AST_op_greater_than_equal AST_op_greater_than_equal;
typedef struct AST_op_function_type AST_op_function_type;
typedef struct AST_incomplete_op_less_than_equal_or_function_type AST_incomplete_op_less_than_equal_or_function_type;
typedef struct AST_incomplete_expression_application AST_incomplete_expression_application;
typedef struct AST_expr_terminator AST_expr_terminator;

// </AST_BEGIN>



abstract struct AST_AST {
  enum AST_node_type type;
  related AST_AST* parent;
};

enum classifier {
  CLASSIFIER_TYPE,
  CLASSIFIER_MODIFIER,
};

enum visibility {
  VISIBILITY_EXTERNAL = 1,
  VISIBILITY_GLOBAL,
  VISIBILITY_MODULE,
  VISIBILITY_LOCAL,
};

struct scope {
  related AST_AST* parent_scope;
  related AST_AST* last; // last child node. First one is simply last->next
  // Sibblings all have the same parent scope
  related AST_AST* next; // last entry points to first one again.
  related MAP(dpa_u_a_bo_unique_t, AST_AST*) map;
};

enum base_type {
  BT_ROUTINE  = 0,
  BT_POINTER  = 1,
  BT_INTEGER  = 2,
  BT_FLOAT    = 3,
  BT_RANGE    = 4,
  BT_OBJECT   = 5,
};

enum valueish_type_inference_flags {
  VRIF_VALUE_START        = 0,
  VRIF_VALUE_IS_ROUTINE   = 1<<(VRIF_VALUE_START+BT_ROUTINE),
  VRIF_VALUE_IS_POINTER   = 1<<(VRIF_VALUE_START+BT_POINTER),
  VRIF_VALUE_IS_INTEGER   = 1<<(VRIF_VALUE_START+BT_INTEGER),
  VRIF_VALUE_IS_FLOAT     = 1<<(VRIF_VALUE_START+BT_FLOAT),
  VRIF_VALUE_NUMERIC_MASK = VRIF_VALUE_IS_INTEGER | VRIF_VALUE_IS_FLOAT,
  VRIF_VALUE_IS_RANGE     = 1<<(VRIF_VALUE_START+BT_RANGE),
  VRIF_VALUE_IS_OBJECT    = 1<<(VRIF_VALUE_START+BT_OBJECT),
  VRIF_VALUE_MASK         = ((1<<6)-1)<<VRIF_VALUE_START,
  VRIF_TYPE_START         = 6,
  VRIF_TYPE_IS_ROUTINE    = 1<<(VRIF_TYPE_START+BT_ROUTINE),
  VRIF_TYPE_IS_POINTER    = 1<<(VRIF_TYPE_START+BT_POINTER),
  VRIF_TYPE_IS_INTEGER    = 1<<(VRIF_TYPE_START+BT_INTEGER),
  VRIF_TYPE_IS_FLOAT      = 1<<(VRIF_TYPE_START+BT_FLOAT),
  VRIF_TYPE_NUMERIC_MASK  = VRIF_TYPE_IS_INTEGER | VRIF_TYPE_IS_FLOAT,
  VRIF_TYPE_IS_RANGE      = 1<<(VRIF_TYPE_START+BT_RANGE),
  VRIF_TYPE_IS_OBJECT     = 1<<(VRIF_TYPE_START+BT_OBJECT),
  VRIF_TYPE_MASK          = ((1<<6)-1)<<VRIF_TYPE_START,
  VRIF_CLASSIFIER_MASK    = 1<<12,
  VRIF_MODIFIER_MASK      = 1<<13,
  VRIF_ALL_MASK           = (1<<14)-1,
};

struct valueish_type {
  bool is_resolved;
  uint8_t pass;
  union {
    struct {
      int inference_flags;
    } inference;
    struct {
      void* todo;
    } resolved;
  };
};

////// Statement //////

abstract struct AST_statement {
  AST_AST ast;
};

struct AST_statement_expression {
  AST_statement statement;
  AST_expression* expression;
};

struct declaration_specifier {
  enum visibility visibility : 8;
  unsigned is_inline : 1;
};

struct AST_declaration { // Note: also used for definitions. Definitions have a value.
  AST_statement statement;
  dpa_u_a_bo_unique_t name;
  AST_expression* expression;
  struct declaration_specifier specifier;
};


////// Blocks //////

abstract struct AST_block {
  AST_AST ast;
};

abstract struct AST_block_declarative {
  AST_block block;
  struct scope scope;
  dpa_u_list(AST_statement*) declarations;
};

struct AST_block_unknown {
  AST_block_declarative block_declarative;
  struct token** token_list;
  size_t token_count;
};

struct AST_block_module {
  AST_block_declarative block_declarative;
};

struct AST_block_code {
  AST_block_declarative block_declarative;
  dpa_u_list(AST_statement*) statement;
  bool is_stackful;
};

struct AST_block_dataflow {
  AST_block block;
};

struct AST_block_struct_type {
  AST_block_declarative block_declarative;
};

struct AST_block_struct_value {
  AST_block_declarative block_declarative;
};

////// Expression //////

abstract struct AST_expression {
  AST_AST ast;
  union {
    struct {
      int precedence : 16; // Only used when constructing the expression in parse_expression
      // Indicates if the expression was parenthesized. Some expressions,
      // like function types ({}<={}) need that information for the AST type inference and fixup phase
      bool is_parentesized : 1;
    };
  };
  struct valueish_type result_type;
};

struct AST_named_constant {
  AST_expression expression;
  dpa_u_a_bo_unique_t name;
};

struct AST_struct_type {
  AST_expression expression;
  AST_block_struct_type* block;
};

struct AST_struct_value {
  AST_expression expression;
  AST_block_struct_value* block;
};

struct AST_string_value {
  AST_expression expression;
  dpa_u_a_bo_unique_t value;
};

struct AST_integer_value {
  AST_expression expression;
  mpz_t value;
};

struct AST_classifier {
  AST_expression expression;
  enum classifier classifier;
};

struct AST_entity_unknown {
  AST_expression expression;
};

struct AST_incomplete_block {
  AST_expression expression;
  AST_block_unknown* block;
  enum AST_node_type target_type;
};

////// Operation //////

abstract struct AST_operator {
  AST_expression expression;
};

abstract struct AST_operator_unary {
  AST_operator operator;
  AST_expression* input;
};

struct AST_op_function {
  AST_operator_unary operator_unary;
  AST_block_code* body;
};

struct AST_op_copy { AST_operator_unary operator_unary; };
struct AST_op_deref { AST_operator_unary operator_unary; };
struct AST_op_ref { AST_operator_unary operator_unary; }; // Only applicable to types
struct AST_op_meta { AST_operator_unary operator_unary; };
struct AST_op_negate { AST_operator_unary operator_unary; };
struct AST_op_invert { AST_operator_unary operator_unary; };
struct AST_op_not { AST_operator_unary operator_unary; };

struct AST_operator_binary {
  AST_operator operator;
  AST_expression* input[2];
};

struct AST_op_member { AST_operator_binary operator_binary; };
struct AST_op_cast { AST_operator_binary operator_binary; };
struct AST_op_function_call { AST_operator_binary operator_binary; };
abstract struct AST_op_assignment { AST_operator_binary operator_binary; };
struct AST_op_assignment_normal { AST_op_assignment assignment; }; // Has verry low precedence
struct AST_op_assignment_inline { AST_op_assignment assignment; }; // Has higher precedence
struct AST_op_subscript { AST_operator_binary operator_binary; };
struct AST_op_minus { AST_operator_binary operator_binary; };
struct AST_op_plus { AST_operator_binary operator_binary; };
struct AST_op_multiply { AST_operator_binary operator_binary; };
struct AST_op_divide { AST_operator_binary operator_binary; };
struct AST_op_reminder { AST_operator_binary operator_binary; };
struct AST_op_divide_reminder { AST_operator_binary operator_binary; };
struct AST_op_power { AST_operator_binary operator_binary; };
struct AST_op_bitshift_left { AST_operator_binary operator_binary; };
struct AST_op_bitshift_right { AST_operator_binary operator_binary; };
struct AST_op_binary_and { AST_operator_binary operator_binary; };
struct AST_op_binary_or { AST_operator_binary operator_binary; };
struct AST_op_binary_xor { AST_operator_binary operator_binary; };
struct AST_op_logic_and { AST_operator_binary operator_binary; };
struct AST_op_logic_or { AST_operator_binary operator_binary; };
struct AST_op_equal { AST_operator_binary operator_binary; };
struct AST_op_not_equal { AST_operator_binary operator_binary; };
struct AST_op_less_than { AST_operator_binary operator_binary; };
struct AST_op_less_than_equal { AST_operator_binary operator_binary; };
struct AST_op_greater_than { AST_operator_binary operator_binary; };
struct AST_op_greater_than_equal { AST_operator_binary operator_binary; };

struct AST_op_function_type { AST_operator_binary operator_binary; };

struct AST_incomplete_op_less_than_equal_or_function_type { AST_operator_binary operator_binary; };

struct AST_incomplete_expression_application {
  // For "type type (value)", we have cast(type,cast(type,value))
  // but for "function (value1) (value2)", we have cast(call(function,value1),value2)
  // This can only be resolved after the type category of the resulting values is known
  AST_operator operator;
  dpa_u_list(AST_expression*) children;
};

struct AST_incomplete_member_or_deref_cast {
  // An expression a.b.c can be a member(member(a,b),c) or a cast(deref(a),cast(deref(b),c)).
  // Because these differ in structure, but we still need to reason about the final type which may be part of
  // a recursive type, we temporarely put it here, and resolve this laterr once we know enough about the types
  // of the identifiers involved.
  // The leftmost expression it applies to is expression.input, for example: "a.b.c -> a" or "f().b.c -> f()"
  AST_operator_unary operator_unary;
  dpa_u_list(struct token_string*) children; // The remaining . and unresolved identifier tokens.
};

// Helper nodes, used when constructing the AST.
struct AST_expr_terminator { AST_expression expression; };
struct AST_op_nothing { AST_operator_unary operator_unary; };


// <AST_END>

static_assert(offsetof(AST_statement, ast) == 0, "AST_statement::ast must be the first member!");
static_assert(offsetof(AST_statement_expression, statement) == 0, "AST_statement_expression::statement must be the first member!");
static_assert(offsetof(AST_declaration, statement) == 0, "AST_declaration::statement must be the first member!");
static_assert(offsetof(AST_block, ast) == 0, "AST_block::ast must be the first member!");
static_assert(offsetof(AST_block_declarative, block) == 0, "AST_block_declarative::block must be the first member!");
static_assert(offsetof(AST_block_unknown, block_declarative) == 0, "AST_block_unknown::block_declarative must be the first member!");
static_assert(offsetof(AST_block_module, block_declarative) == 0, "AST_block_module::block_declarative must be the first member!");
static_assert(offsetof(AST_block_code, block_declarative) == 0, "AST_block_code::block_declarative must be the first member!");
static_assert(offsetof(AST_block_dataflow, block) == 0, "AST_block_dataflow::block must be the first member!");
static_assert(offsetof(AST_block_struct_type, block_declarative) == 0, "AST_block_struct_type::block_declarative must be the first member!");
static_assert(offsetof(AST_block_struct_value, block_declarative) == 0, "AST_block_struct_value::block_declarative must be the first member!");
static_assert(offsetof(AST_expression, ast) == 0, "AST_expression::ast must be the first member!");
static_assert(offsetof(AST_named_constant, expression) == 0, "AST_named_constant::expression must be the first member!");
static_assert(offsetof(AST_struct_type, expression) == 0, "AST_struct_type::expression must be the first member!");
static_assert(offsetof(AST_struct_value, expression) == 0, "AST_struct_value::expression must be the first member!");
static_assert(offsetof(AST_string_value, expression) == 0, "AST_string_value::expression must be the first member!");
static_assert(offsetof(AST_integer_value, expression) == 0, "AST_integer_value::expression must be the first member!");
static_assert(offsetof(AST_classifier, expression) == 0, "AST_classifier::expression must be the first member!");
static_assert(offsetof(AST_entity_unknown, expression) == 0, "AST_entity_unknown::expression must be the first member!");
static_assert(offsetof(AST_incomplete_block, expression) == 0, "AST_incomplete_block::expression must be the first member!");
static_assert(offsetof(AST_operator, expression) == 0, "AST_operator::expression must be the first member!");
static_assert(offsetof(AST_operator_unary, operator) == 0, "AST_operator_unary::operator must be the first member!");
static_assert(offsetof(AST_op_function, operator_unary) == 0, "AST_op_function::operator_unary must be the first member!");
static_assert(offsetof(AST_op_copy, operator_unary) == 0, "AST_op_copy::operator_unary must be the first member!");
static_assert(offsetof(AST_op_deref, operator_unary) == 0, "AST_op_deref::operator_unary must be the first member!");
static_assert(offsetof(AST_op_ref, operator_unary) == 0, "AST_op_ref::operator_unary must be the first member!");
static_assert(offsetof(AST_op_meta, operator_unary) == 0, "AST_op_meta::operator_unary must be the first member!");
static_assert(offsetof(AST_op_negate, operator_unary) == 0, "AST_op_negate::operator_unary must be the first member!");
static_assert(offsetof(AST_op_invert, operator_unary) == 0, "AST_op_invert::operator_unary must be the first member!");
static_assert(offsetof(AST_op_not, operator_unary) == 0, "AST_op_not::operator_unary must be the first member!");
static_assert(offsetof(AST_operator_binary, operator) == 0, "AST_operator_binary::operator must be the first member!");
static_assert(offsetof(AST_op_member, operator_binary) == 0, "AST_op_member::operator_binary must be the first member!");
static_assert(offsetof(AST_op_cast, operator_binary) == 0, "AST_op_cast::operator_binary must be the first member!");
static_assert(offsetof(AST_op_function_call, operator_binary) == 0, "AST_op_function_call::operator_binary must be the first member!");
static_assert(offsetof(AST_op_assignment, operator_binary) == 0, "AST_op_assignment::operator_binary must be the first member!");
static_assert(offsetof(AST_op_assignment_normal, assignment) == 0, "AST_op_assignment_normal::assignment must be the first member!");
static_assert(offsetof(AST_op_assignment_inline, assignment) == 0, "AST_op_assignment_inline::assignment must be the first member!");
static_assert(offsetof(AST_op_subscript, operator_binary) == 0, "AST_op_subscript::operator_binary must be the first member!");
static_assert(offsetof(AST_op_minus, operator_binary) == 0, "AST_op_minus::operator_binary must be the first member!");
static_assert(offsetof(AST_op_plus, operator_binary) == 0, "AST_op_plus::operator_binary must be the first member!");
static_assert(offsetof(AST_op_multiply, operator_binary) == 0, "AST_op_multiply::operator_binary must be the first member!");
static_assert(offsetof(AST_op_divide, operator_binary) == 0, "AST_op_divide::operator_binary must be the first member!");
static_assert(offsetof(AST_op_reminder, operator_binary) == 0, "AST_op_reminder::operator_binary must be the first member!");
static_assert(offsetof(AST_op_divide_reminder, operator_binary) == 0, "AST_op_divide_reminder::operator_binary must be the first member!");
static_assert(offsetof(AST_op_power, operator_binary) == 0, "AST_op_power::operator_binary must be the first member!");
static_assert(offsetof(AST_op_bitshift_left, operator_binary) == 0, "AST_op_bitshift_left::operator_binary must be the first member!");
static_assert(offsetof(AST_op_bitshift_right, operator_binary) == 0, "AST_op_bitshift_right::operator_binary must be the first member!");
static_assert(offsetof(AST_op_binary_and, operator_binary) == 0, "AST_op_binary_and::operator_binary must be the first member!");
static_assert(offsetof(AST_op_binary_or, operator_binary) == 0, "AST_op_binary_or::operator_binary must be the first member!");
static_assert(offsetof(AST_op_binary_xor, operator_binary) == 0, "AST_op_binary_xor::operator_binary must be the first member!");
static_assert(offsetof(AST_op_logic_and, operator_binary) == 0, "AST_op_logic_and::operator_binary must be the first member!");
static_assert(offsetof(AST_op_logic_or, operator_binary) == 0, "AST_op_logic_or::operator_binary must be the first member!");
static_assert(offsetof(AST_op_equal, operator_binary) == 0, "AST_op_equal::operator_binary must be the first member!");
static_assert(offsetof(AST_op_not_equal, operator_binary) == 0, "AST_op_not_equal::operator_binary must be the first member!");
static_assert(offsetof(AST_op_less_than, operator_binary) == 0, "AST_op_less_than::operator_binary must be the first member!");
static_assert(offsetof(AST_op_less_than_equal, operator_binary) == 0, "AST_op_less_than_equal::operator_binary must be the first member!");
static_assert(offsetof(AST_op_greater_than, operator_binary) == 0, "AST_op_greater_than::operator_binary must be the first member!");
static_assert(offsetof(AST_op_greater_than_equal, operator_binary) == 0, "AST_op_greater_than_equal::operator_binary must be the first member!");
static_assert(offsetof(AST_op_function_type, operator_binary) == 0, "AST_op_function_type::operator_binary must be the first member!");
static_assert(offsetof(AST_incomplete_op_less_than_equal_or_function_type, operator_binary) == 0, "AST_incomplete_op_less_than_equal_or_function_type::operator_binary must be the first member!");
static_assert(offsetof(AST_incomplete_expression_application, operator) == 0, "AST_incomplete_expression_application::operator must be the first member!");
static_assert(offsetof(AST_incomplete_member_or_deref_cast, operator_unary) == 0, "AST_incomplete_member_or_deref_cast::operator_unary must be the first member!");
static_assert(offsetof(AST_expr_terminator, expression) == 0, "AST_expr_terminator::expression must be the first member!");
static_assert(offsetof(AST_op_nothing, operator_unary) == 0, "AST_op_nothing::operator_unary must be the first member!");

// </AST_END>


enum ast_it_flags {
  AST_IT_F_NO_NULL      = 1<<0,
  AST_IT_F_NON_CHILDREN = 1<<1,
  AST_IT_F_NO_MEMBER    = 1<<2,
  AST_IT_F_NO_LIST      = 1<<3,
  AST_IT_F_NO_MAP       = 1<<4,
};

typedef struct AST_IT AST_IT;
struct AST_IT {
  const AST_AST* ast;
  AST_AST **node;
  union {
    AST_AST **end;
    dpa_u_map_string_it_fast_t  map_string;
    dpa_u_map_pointer_it_fast_t map_pointer;
    dpa_u_map_uc_it_fast_t      map_uc;
    dpa_u_map_us_it_fast_t      map_us;
    dpa_u_map_u_it_fast_t       map_u;
    dpa_u_map_lu_it_fast_t      map_lu;
    dpa_u_map_llu_it_fast_t     map_llu;
  } it;
  void* entry;
  int child;
  enum AST_M_field_type type : 8; 
  enum ast_it_flags flags : 8;
};

bool AST_IT_next(AST_IT*restrict ast);

void print_ast_tree(const AST_AST* ast, int indent);
void print_ast_node(const AST_AST* ast, int indent);

inline struct scope* AST_get_scope(AST_AST* ast){
  if(AST_is(ast->type, block_declarative))
    return &dpa_u_container_of(ast, AST_block_declarative, block.ast)->scope;
  return 0;
}

inline AST_AST* scope_get_next(struct scope* s){
  if(!s->last)
    return 0;
  return AST_get_scope(s->last)->next;
}

extern const struct AST_M_type ast_type_meta[];


#undef related
#undef abstract
#endif
