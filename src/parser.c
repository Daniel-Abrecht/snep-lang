#include <ast.h>
#include <utils.h>
#include <parser.h>
#include <tokenizer.h>
#include <dpa/utils/map.h>

static void* AST_new_g(enum AST_node_type type){
  const AST_M_type*const restrict ast_meta = &ast_type_meta[type];
  // fprintf(stderr, "type: %d size: %d\n", type, ast_meta->size);
  AST_AST* ast = calloc(1, ast_meta->size);
  ast->type = type;
  if(AST_is(type, expression)){
    AST_expression* expression = dpa_u_container_of(ast, AST_expression, ast);
    expression->result_type.inference.inference_flags = VRIF_ALL_MASK;
  }
  return ast;
}
#define AST_new(NAME) ((AST_##NAME*)AST_new_g(AST_T_##NAME))

static inline bool token_is_keyword(const struct token*restrict token, dpa_u_a_bo_unique_t bo){
  if(token->type != TOKEN_KEYWORD)
    return false;
  return dpa_u_bo_is_equal(((const struct token_string*)token)->value, bo);
}

static inline bool token_is_identifier(const struct token*restrict token, dpa_u_a_bo_unique_t bo){
  if(token->type != TOKEN_IDENTIFIER)
    return false;
  return dpa_u_bo_is_equal(((const struct token_string*)token)->value, bo);
}

static inline bool token_is_operator(const struct token*restrict token, dpa_u_a_bo_unique_t bo){
  if(token->type != TOKEN_OPERATOR)
    return false;
  return dpa_u_bo_is_equal(((const struct token_string*)token)->value, bo);
}


void infer_expression_type_fixup(AST_expression**const pexpr);
AST_block* parse_block_declarative(AST_block_unknown* ub, enum AST_node_type type);


#define MAX_PRECEDENCE 0x7FFF

struct operator_parser_meta {
  // 0 is reserved for none. A prefix has no left precedence, a suffix no right precedence.
  // The first bit is used for the direction in case of same precedence, odd numbers are right to left.
  int16_t precedence[2];
  enum AST_node_type ast_type;
};

struct operator_parser_meta_list {
  int count;
  const struct operator_parser_meta* list;
};


const struct operator_parser_meta_list opmeta[] = {
  [TOKEN_OP_PTR] = { // '
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0100,0x0000}, AST_T_op_ref}, // a'
    },
  },
  [TOKEN_OP_META] = { // @
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0100,0x0000}, AST_T_op_meta},
    },
  },
  [TOKEN_OP_AND] = { // &
    .count = 2,
    .list = (const struct operator_parser_meta[]){
      {{0x0C00,0x0C00}, AST_T_op_binary_and}, // a & b
      // Note: `&` results in a pointer value, no value can be applied to a pointer value, so `a & b` is never a suffix operator.
      // The reason `'` and `*` are different operators is because if `*` was reused, then `a * b` could either mean cast b to a*, or multiply a and b.
      {{0x0100,0x0000}, AST_T_op_copy}, // a&
    },
  },
  [TOKEN_OP_DOT] = { // .
    // This one is handled in a special way. Things like `value.member.member` or `value...member.member.` are put in
    // this temporary AST node. That is because it could also be `type. type. value`, for example, the `.` removing an
    // indirrection from a pointer type before the value is cast to it. It will later be translated into the proper AST,
    // node when what the identifiers refer to has been resolved. Crucially, the structure of the resulting tree is
    // very different depending on what the constituents turn out to be, which is why we can't break it don wurrther at
    // this point.
    .count = 2,
    .list = (const struct operator_parser_meta[]){
      {{0x0100,0x0000}, AST_T_incomplete_member_or_deref_cast},
      {{0x0100,0x0000}, AST_T_op_deref},
    },
  },
  [TOKEN_OP_DEFINE] = { // =
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0401,0x1201}, AST_T_op_assignment_normal},
    },
  },
  [TOKEN_OP_ASSIGN] = { // :=
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0401,0x0D01}, AST_T_op_assignment_inline},
    },
  },
  [TOKEN_OP_POWER] = { // **
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0601,0x0601}, AST_T_op_power}, // a**b
    },
  },
  [TOKEN_OP_MINUS] = { // -
    .count = 2,
    .list = (const struct operator_parser_meta[]){
      {{0x0A00,0x0A00}, AST_T_op_minus}, // a - b
      {{0x0000,0x0701}, AST_T_op_negate}, // -x
    },
  },
  [TOKEN_OP_NOT] = { // ~
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0000,0x0701}, AST_T_op_invert}, // ~x
    },
  },
  [TOKEN_OP_LOGIC_NOT] = { // !
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0000,0x0701}, AST_T_op_not}, // !x
    },
  },
  [TOKEN_OP_SHIFT_LEFT] = { // <<
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0B00,0x0800}, AST_T_op_bitshift_left}, // a << b
    },
  },
  [TOKEN_OP_SHIFT_RIGHT] = { // >>
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0B00,0x0800}, AST_T_op_bitshift_right}, // a >> b
    },
  },
  [TOKEN_OP_MUL] = { // *
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0900,0x0900}, AST_T_op_multiply}, // a * b
    },
  },
  [TOKEN_OP_DIV] = { // /
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0900,0x0900}, AST_T_op_divide}, // a / b
    },
  },
  [TOKEN_OP_MOD] = { // %
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0900,0x0900}, AST_T_op_reminder}, // a % b
    },
  },
  [TOKEN_OP_DIVMOD] = { // /%
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0900,0x0900}, AST_T_op_divide_reminder}, // a /% b
    },
  },
  [TOKEN_OP_PLUS] = { // +
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0A00,0x0A00}, AST_T_op_plus}, // a + b
    },
  },
  [TOKEN_OP_OR] = { // |
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0C00,0x0C00}, AST_T_op_binary_or}, // a | b
    },
  },
  [TOKEN_OP_XOR] = { // ^
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0C00,0x0C00}, AST_T_op_binary_xor}, // a ^ b
    },
  },
  [TOKEN_OP_LE] = { // <
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0D00,0x0D00}, AST_T_op_less_than}, // a < b
    },
  },
  [TOKEN_OP_GT] = { // >
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0D00,0x0D00}, AST_T_op_greater_than}, // a > b
    },
  },
  [TOKEN_OP_LTE] = { // <=
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0D00,0x0D00}, AST_T_incomplete_op_less_than_equal_or_function_type}, // a <= b
    },
  },
  [TOKEN_OP_GTE] = { // >=
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0D00,0x0D00}, AST_T_op_greater_than_equal}, // a >= b
    },
  },
  [KW_AS] = { // as
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x0E01,0x0301}, AST_T_op_cast}, // a as b
    },
  },
  [TOKEN_OP_EQ] = { // ==
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x1000,0x1000}, AST_T_op_equal}, // a == b
    },
  },
  [TOKEN_OP_NEQ] = { // !=
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x1000,0x1000}, AST_T_op_not_equal}, // a != b
    },
  },
  [TOKEN_OP_LOGIC_AND] = { // &&
    .count = 2,
    .list = (const struct operator_parser_meta[]){
      {{0x1100,0x1100}, AST_T_op_logic_and}, // a && b
      {{0x0100,0x0000}, AST_T_op_copy}, // a&
    },
  },
  [TOKEN_OP_LOGIC_OR] = { // ||
    .count = 1,
    .list = (const struct operator_parser_meta[]){
      {{0x1200,0x1200}, AST_T_op_logic_or}, // a || b
    },
  },
};
const size_t opmeta_count = sizeof(opmeta)/sizeof(*opmeta);

bool AST_replace(AST_AST* old_child, AST_AST* new_child){
  if(old_child == new_child)
    return true;
  if(new_child && new_child->parent)
    AST_replace(new_child, 0);
  if(!old_child->parent)
    return !new_child;
  for(AST_IT it = {.ast=old_child->parent, .flags=AST_IT_F_NO_NULL}; AST_IT_next(&it); ){
    if(*it.node != old_child)
      continue;
    *it.node = new_child;
    break;
  }
  if(new_child)
    new_child->parent = old_child->parent;
  old_child->parent = 0;
  return true;
}


AST_expression* find_node_to_insert_above_by_precedence(
  AST_expression* top,
  int left_precedence
){
  if(top) while(top->ast.parent){
    AST_expression* parent;
    {
      AST_AST* n = top->ast.parent;
      if(!AST_is(n->type, expression)){
        fprintf(stderr, "node is not an expression\n");
        exit(99);
      }
      parent = dpa_u_container_of(n, AST_expression, ast);
    }
    if( (top->precedence == left_precedence && !(top->precedence & 1)) // Same precedence, and left to right
      || parent->precedence > left_precedence
    ) return top;
    top = parent;
  }
  return 0;
}


void insert_node_by_precedence(
  AST_expression* top,
  AST_expression* node,
  int left_precedence
){
  if(top) while(top->ast.parent){
    AST_expression* parent;
    {
      AST_AST* n = top->ast.parent;
      if(!AST_is(n->type, expression)){
        fprintf(stderr, "node is not an expression\n");
        exit(99);
      }
      parent = dpa_u_container_of(n, AST_expression, ast);
    }
    if( (top->precedence == left_precedence && !(top->precedence & 1)) // Same precedence, and left to right
      || parent->precedence > left_precedence
    ){
      AST_replace(&top->ast, &node->ast);
      if(AST_is(node->ast.type, operator_unary)){
        AST_operator_unary* op = dpa_u_container_of(node, AST_operator_unary, operator.expression);
        op->input = top;
        top->ast.parent = &node->ast;
      }else if(AST_is(node->ast.type, operator_binary)){
        AST_operator_binary* op = dpa_u_container_of(node, AST_operator_binary, operator.expression);
        op->input[0] = top;
        top->ast.parent = &node->ast;
      }else{
        fprintf(stderr, "node is of an unsupported type\n");
        exit(99);
      }
      // fprintf(stderr, "---\n");
      // print_ast_tree(&top->ast, 0);
      // print_ast_tree(&node->ast, 0);
      // fprintf(stderr, "---\n");
      return;
    }
    top = parent;
  }
  fprintf(stderr, "insert_node_by_precedence failed to find the right place to insert the operator\n");
  exit(99);
}

static bool is_numeric_operator(enum AST_node_type t){
  switch(t){
    // unary
    case AST_T_op_negate:
    case AST_T_op_invert:
    // binary
    case AST_T_op_minus:
    case AST_T_op_plus:
    case AST_T_op_multiply:
    case AST_T_op_divide:
    case AST_T_op_reminder:
    case AST_T_op_divide_reminder:
    case AST_T_op_power:
    case AST_T_op_bitshift_left:
    case AST_T_op_bitshift_right:
    case AST_T_op_binary_and:
    case AST_T_op_binary_or:
    case AST_T_op_binary_xor:
      return true;
    default: return false;
  }
}

static bool is_boolean_operator(enum AST_node_type t){
  switch(t){
    // unary
    case AST_T_op_not:
    // binary
    case AST_T_op_logic_and:
    case AST_T_op_logic_or:
    case AST_T_op_equal:
    case AST_T_op_not_equal:
    case AST_T_op_less_than:
    case AST_T_op_less_than_equal:
    case AST_T_op_greater_than:
    case AST_T_op_greater_than_equal:
      return true;
    default: return false;
  }
}

int expression_get_inference_flags(AST_expression* expr){
  if(expr->result_type.is_resolved){
    // TODO
    return VRIF_ALL_MASK;
  }else{
    return expr->result_type.inference.inference_flags;
  }
}

int set_initial_child_subset_trivial(AST_expression* expr, int inference_flags){
  enum AST_node_type type = expr->ast.type;
  if(AST_is(type, operator_unary)){
    AST_operator_unary* op = dpa_u_container_of(expr, AST_operator_unary, operator.expression);
    if(!op->input->result_type.is_resolved)
      return ch_set_and(&op->input->result_type.inference.inference_flags, inference_flags);
  }else if(AST_is(type, operator_binary)){
    int ret = 0;
    AST_operator_binary* op = dpa_u_container_of(expr, AST_operator_binary, operator.expression);
    if(!op->input[1]->result_type.is_resolved)
      ret |= ch_set_and(&op->input[1]->result_type.inference.inference_flags, inference_flags)<<1;
    if(!op->input[0]->result_type.is_resolved)
      ret |= ch_set_and(&op->input[0]->result_type.inference.inference_flags, inference_flags)<<0;
    return ret;
  }else{
    fprintf(stderr, "set_initial_child_subset_trivial is not applicable to AST Type %s\n", ast_type_meta[type].name);
    exit(99);
  }
  return 0;
}

static const int classifier_to_inferece_flags[] = {
  [CLASSIFIER_TYPE] = VRIF_TYPE_MASK,
  [CLASSIFIER_MODIFIER] = VRIF_MODIFIER_MASK,
};

static void incomplete_expression_application_common_early_inference(AST_incomplete_expression_application* iexa, bool fixup){
  AST_expression**const children = dpa_u_list_data(&iexa->children);
  const size_t initial_children_count = dpa_u_list_length(&iexa->children);
  size_t children_count = initial_children_count;
  if(children_count && !children[0]->result_type.is_resolved)
    if(ch_set_and(&children[0]->result_type.inference.inference_flags, VRIF_VALUE_IS_ROUTINE | VRIF_TYPE_MASK | VRIF_CLASSIFIER_MASK) && fixup)
      infer_expression_type_fixup(&children[0]);
  int returnable_subset = VRIF_VALUE_MASK | VRIF_TYPE_MASK;
  int inference_flags = VRIF_VALUE_MASK | VRIF_TYPE_MASK;
  for(size_t i=children_count; i--; ){
    AST_expression*const child = children[i];
    if(!child->result_type.is_resolved)
      child->result_type.inference.inference_flags &= inference_flags;
    int cif = expression_get_inference_flags(child);
    if(cif){
      if(child->ast.type == AST_T_classifier){
        AST_classifier* classifier = dpa_u_container_of(child, AST_classifier, expression);
        int f = classifier_to_inferece_flags[classifier->classifier];
        if(i == children_count-1){
          child->result_type.is_resolved = false;
          child->result_type.inference.inference_flags = 0;
          // TODO: produce an error instead
        }else{
          if(!children[i+1]->result_type.is_resolved)
            if(ch_set_and(&children[i+1]->result_type.inference.inference_flags, f | VRIF_VALUE_IS_ROUTINE) && fixup)
              infer_expression_type_fixup(&(AST_expression*){children[i+1]});
        }
        returnable_subset &= f;
      }else if(cif & VRIF_VALUE_IS_ROUTINE && i != children_count-1){
        returnable_subset = VRIF_VALUE_MASK | VRIF_TYPE_MASK;
      }else{
        int t = 0;
        if(i > 0)
          t |= cif & VRIF_VALUE_MASK;
        if(!t)
          t |= (returnable_subset & (cif >> (VRIF_TYPE_START-VRIF_VALUE_START)) & VRIF_VALUE_MASK);
        if(i > 0 && cif & VRIF_TYPE_MASK && returnable_subset & VRIF_VALUE_MASK & ~VRIF_VALUE_IS_ROUTINE)
          t |= VRIF_VALUE_IS_OBJECT;
        t |= (cif & returnable_subset & (VRIF_TYPE_MASK|VRIF_MODIFIER_MASK));
        returnable_subset = t;
      }
      if(i>0 && !(cif & ~(VRIF_VALUE_MASK & ~VRIF_VALUE_IS_ROUTINE))){
        if(!children[i-1]->result_type.is_resolved)
          if(ch_set_and(&children[i-1]->result_type.inference.inference_flags, VRIF_VALUE_MASK | VRIF_TYPE_IS_OBJECT | VRIF_CLASSIFIER_MASK | ((cif & VRIF_VALUE_MASK)<<(VRIF_TYPE_START-VRIF_VALUE_START))) && fixup)
            infer_expression_type_fixup(&(AST_expression*){children[i-1]});
      }
    }
    inference_flags = VRIF_VALUE_MASK | VRIF_TYPE_MASK | VRIF_CLASSIFIER_MASK;
  }
  if(initial_children_count - children_count)
    dpa_u_list_shrink(&iexa->children, initial_children_count - children_count);
  iexa->operator.expression.result_type.inference.inference_flags &= returnable_subset;
}

bool infer_same_type(struct valueish_type* a, struct valueish_type* b){
  if(a->is_resolved && b->is_resolved){
    // TODO: assert equality
    return false;
  }else if(a->is_resolved){
    *b = *a;
    return true;
  }else if(b->is_resolved){
    *a = *b;
    return false;
  }else{
    int subset = a->inference.inference_flags & b->inference.inference_flags;
    a->inference.inference_flags = subset;
    b->inference.inference_flags = subset;
    return true;
  }
}

void infer_initial_expression_type_single(AST_expression* expr){
  // In this function, 2 things are done:
  // 1) Narrow the possible returnable things of the inputs of operations to what the operation may take
  // 2) Narrow the things it can return to anything the expression could return
  // For the most part, the AST is traversed upwards here
  if(expr->result_type.is_resolved)
    return;
  // TODO: also fill in parent_input_type in child nodes. a * b -> numeric * numeric -> numeric
  enum AST_node_type type = expr->ast.type;
  const int parent_input_subset = expr->result_type.inference.inference_flags;
  int returnable_subset = VRIF_ALL_MASK & ~VRIF_CLASSIFIER_MASK; // Only a classifer can rersult in a classifer
  if(is_numeric_operator(type)){ // numeric -> numeric
    set_initial_child_subset_trivial(expr, VRIF_VALUE_NUMERIC_MASK);
    returnable_subset = VRIF_VALUE_NUMERIC_MASK;
  }else if(type == AST_T_incomplete_op_less_than_equal_or_function_type){
    set_initial_child_subset_trivial(expr, VRIF_VALUE_NUMERIC_MASK | VRIF_TYPE_MASK | VRIF_CLASSIFIER_MASK | VRIF_MODIFIER_MASK);
    returnable_subset = VRIF_VALUE_IS_INTEGER | VRIF_TYPE_IS_ROUTINE;
  }else if(type == AST_T_op_less_than_equal){
    set_initial_child_subset_trivial(expr, VRIF_VALUE_NUMERIC_MASK);
    returnable_subset = VRIF_VALUE_IS_INTEGER;
  }else if(type == AST_T_op_function_type){
    set_initial_child_subset_trivial(expr, VRIF_TYPE_MASK | VRIF_CLASSIFIER_MASK | VRIF_MODIFIER_MASK);
    returnable_subset = VRIF_VALUE_IS_INTEGER;
  }else if(is_boolean_operator(type)){ // NUMERIC|pointer -> boolean
    set_initial_child_subset_trivial(expr, VRIF_VALUE_NUMERIC_MASK | VRIF_VALUE_IS_POINTER);
    // TODO: put resolved bool type here
    // expr->result_type.is_resolved = true;
    // expr->result_type.resolved.type = &primitive_type_boolean;
    returnable_subset = VRIF_VALUE_IS_INTEGER;
  }else if(type == AST_T_op_copy){
    set_initial_child_subset_trivial(expr, VRIF_VALUE_MASK);
    returnable_subset = VRIF_VALUE_IS_POINTER;
  }else if(type == AST_T_op_function){
    set_initial_child_subset_trivial(expr, VRIF_TYPE_IS_ROUTINE);
    returnable_subset = VRIF_VALUE_IS_ROUTINE;
  }else if(type == AST_T_op_cast){
  }else if(type == AST_T_op_member){
    set_initial_child_subset_trivial(expr, VRIF_VALUE_IS_OBJECT | VRIF_VALUE_IS_POINTER);
  }else if(type == AST_T_op_deref){
    int cflags = 0;
    if(parent_input_subset & VRIF_VALUE_MASK){
      cflags |= VRIF_VALUE_IS_POINTER;
    }
    if(parent_input_subset & VRIF_TYPE_MASK){
      cflags |= VRIF_TYPE_IS_POINTER;
    }
    set_initial_child_subset_trivial(expr, cflags);
  }else if(type == AST_T_op_subscript){
    AST_operator_binary* dc = dpa_u_container_of(expr, AST_operator_binary, operator.expression);
    if(!dc->input[0]->result_type.is_resolved)
      dc->input[0]->result_type.inference.inference_flags &= VRIF_VALUE_IS_OBJECT | VRIF_VALUE_IS_POINTER;
    if(!dc->input[1]->result_type.is_resolved)
      dc->input[1]->result_type.inference.inference_flags &= VRIF_VALUE_IS_OBJECT | VRIF_VALUE_IS_INTEGER/* | VRIF_TYPE_IS_MEMBER*/;
  }else if(type == AST_T_op_ref){
    set_initial_child_subset_trivial(expr, VRIF_TYPE_MASK);
    returnable_subset = VRIF_TYPE_IS_POINTER;
  }else if(type == AST_T_op_meta){
    set_initial_child_subset_trivial(expr, VRIF_TYPE_MASK | VRIF_VALUE_MASK);
    returnable_subset = VRIF_VALUE_IS_OBJECT;
  }else if(type == AST_T_incomplete_expression_application){
    incomplete_expression_application_common_early_inference(dpa_u_container_of(expr, AST_incomplete_expression_application, operator.expression), false);
  }else if(type == AST_T_incomplete_member_or_deref_cast){
    AST_incomplete_member_or_deref_cast* dc = dpa_u_container_of(expr, AST_incomplete_member_or_deref_cast, operator_unary.operator.expression);
    if(!dc->operator_unary.input->result_type.is_resolved)
      dc->operator_unary.input->result_type.inference.inference_flags &= VRIF_TYPE_IS_POINTER | VRIF_VALUE_IS_POINTER | VRIF_VALUE_IS_OBJECT;
    returnable_subset = VRIF_VALUE_MASK | VRIF_TYPE_MASK | VRIF_MODIFIER_MASK;
  }else if(AST_is(type, op_assignment)){
    AST_operator_binary* dc = dpa_u_container_of(expr, AST_operator_binary, operator.expression);
    if(!dc->input[0]->result_type.is_resolved)
      dc->input[0]->result_type.inference.inference_flags &= VRIF_VALUE_IS_POINTER;
    infer_same_type(&dc->input[1]->result_type, &expr->result_type);
  }else if(type == AST_T_incomplete_block){
    enum AST_node_type subtype = dpa_u_container_of(expr, AST_incomplete_block, expression)->target_type;
    if(AST_is(subtype, block_struct_value)){
      returnable_subset = VRIF_VALUE_MASK;
    }else if(AST_is(subtype, block_struct_type)){
      returnable_subset = VRIF_TYPE_MASK;
    }else{
      returnable_subset = VRIF_VALUE_MASK | VRIF_TYPE_IS_OBJECT;
    }
  }else if(AST_is(type, struct_value)){
    returnable_subset = VRIF_VALUE_MASK;
  }else if(AST_is(type, struct_type)){
    returnable_subset = VRIF_TYPE_MASK;
  }else if(type == AST_T_named_constant){
    returnable_subset = VRIF_ALL_MASK;
  }else if(type == AST_T_entity_unknown){
    returnable_subset = VRIF_ALL_MASK;
  }else if(type == AST_T_string_value){
    returnable_subset = VRIF_VALUE_IS_OBJECT; // TODO: Fill in the resolved type instead
  }else if(type == AST_T_integer_value){
    returnable_subset = VRIF_VALUE_IS_INTEGER;
  }else if(type == AST_T_classifier){ // TODO: This should probably be an unary operator rather than a valueish
    enum classifier classifier = dpa_u_container_of(expr, AST_classifier, expression)->classifier;
    returnable_subset = VRIF_CLASSIFIER_MASK;
  }else{
    printf("Warning: infer_initial_expression_type: AST node type %s unhandled!\n", ast_type_meta[type].name);
  }
  expr->result_type.inference.inference_flags = parent_input_subset & returnable_subset;
  if(!expr->result_type.inference.inference_flags){
    fprintf(stderr, "Invalid expression, no overlap between allowed parameter types of parent operation and possible return types of current operation. AST Node: %s flags: 0x%X & 0x%X\n", ast_type_meta[type].name, parent_input_subset, returnable_subset);
    exit(99);
  }
  expr->result_type.pass = 1;
}

void infer_expression_type_fixup(AST_expression**const pexpr){
  // This is called after the initial upwards type inference pass, going back from the top down
  // Here, the return type is further narrowed, and if incomplete nodes can be resolved or simplified, that's done here.
  AST_expression* expr = *pexpr;
  enum AST_node_type type = expr->ast.type;
  if(type == AST_T_incomplete_block){
    AST_incomplete_block* ib = dpa_u_container_of(expr, AST_incomplete_block, expression);
    if(!ib->target_type){
      int inference_flags = expression_get_inference_flags(&ib->expression);
      if(inference_flags){
        if(inference_flags == VRIF_VALUE_IS_ROUTINE){
          ib->target_type = AST_T_block_code;
        }else if(!(inference_flags & ~(VRIF_VALUE_MASK & ~VRIF_VALUE_IS_ROUTINE))){
          ib->target_type = AST_T_block_struct_value;
        }else if(!(inference_flags & ~VRIF_TYPE_MASK)){
          ib->target_type = AST_T_block_struct_type;
        }
      }
    }
  }else if(type == AST_T_incomplete_expression_application){
    incomplete_expression_application_common_early_inference(dpa_u_container_of(expr, AST_incomplete_expression_application, operator.expression), true);
  }else if(AST_is(type, op_assignment)){
    AST_operator_binary* dc = dpa_u_container_of(expr, AST_operator_binary, operator.expression);
    if(infer_same_type(&expr->result_type, &dc->input[1]->result_type))
      infer_expression_type_fixup(&dc->input[1]);
  }else if(is_numeric_operator(type)){ // numeric -> numeric
    AST_operator_binary* dc = dpa_u_container_of(expr, AST_operator_binary, operator.expression);
    int a = expression_get_inference_flags(dc->input[0]);
    int b = expression_get_inference_flags(dc->input[0]);
    int result_type = 0;
    if(!(a & VRIF_VALUE_IS_INTEGER) || !(b & VRIF_VALUE_IS_INTEGER)){
      result_type = VRIF_VALUE_IS_FLOAT;
    }else{
      result_type = a & b & VRIF_VALUE_NUMERIC_MASK;
    }
    if(!expr->result_type.is_resolved)
      expr->result_type.inference.inference_flags = result_type;
  }else if(type == AST_T_incomplete_op_less_than_equal_or_function_type){
    AST_incomplete_op_less_than_equal_or_function_type* ex = dpa_u_container_of(expr, AST_incomplete_op_less_than_equal_or_function_type, operator_binary.operator.expression);
    if(!expr->result_type.is_resolved){
      int fa = expression_get_inference_flags(ex->operator_binary.input[0]);
      int fb = expression_get_inference_flags(ex->operator_binary.input[1]);
      if(!(fa & ~VRIF_VALUE_MASK) || !(fb & ~VRIF_VALUE_MASK))
        expr->result_type.inference.inference_flags &= VRIF_VALUE_NUMERIC_MASK;
      if(!(fa & VRIF_VALUE_NUMERIC_MASK) || !(fb & VRIF_VALUE_NUMERIC_MASK))
        expr->result_type.inference.inference_flags &= VRIF_TYPE_IS_ROUTINE;
    }
    AST_operator_binary* binop = dpa_u_container_of(expr, AST_operator_binary, operator.expression);
    int cmask = 0;
    int flags = expression_get_inference_flags(expr);
    if(!expr->is_parentesized || flags == VRIF_VALUE_IS_INTEGER){
      AST_op_less_than_equal* exle = AST_new(op_less_than_equal);
      binop = &exle->operator_binary;
      AST_replace(&expr->ast, &binop->operator.expression.ast);
      *binop = ex->operator_binary;
      binop->operator.expression.ast.type = AST_T_op_less_than_equal;
      binop->input[0]->ast.parent = &binop->operator.expression.ast;
      binop->input[1]->ast.parent = &binop->operator.expression.ast;
      free(expr); expr = &binop->operator.expression;
      cmask |= set_initial_child_subset_trivial(expr, VRIF_VALUE_NUMERIC_MASK);
    }else if(flags == VRIF_TYPE_IS_ROUTINE){
      AST_op_function_type* exfu = AST_new(op_function_type);
      binop = &exfu->operator_binary;
      *binop = ex->operator_binary;
      AST_replace(&expr->ast, &binop->operator.expression.ast);
      binop->operator.expression.ast.type = AST_T_op_function_type;
      binop->input[0]->ast.parent = &binop->operator.expression.ast;
      binop->input[1]->ast.parent = &binop->operator.expression.ast;
      free(expr); expr = &binop->operator.expression;
      cmask |= set_initial_child_subset_trivial(expr, VRIF_TYPE_MASK | VRIF_CLASSIFIER_MASK | VRIF_MODIFIER_MASK);
    }
    if(cmask & 0) infer_expression_type_fixup(&binop->input[0]);
    if(cmask & 1) infer_expression_type_fixup(&binop->input[1]);
  }
  *pexpr = expr;
}

void infer_initial_expression_type(AST_expression* expr){
  if(expr->result_type.pass != 0){
    infer_expression_type_fixup(&expr);
    return;
  }
  infer_initial_expression_type_single(expr);
  for(AST_IT it={.ast=&expr->ast, .flags=AST_IT_F_NO_NULL}; AST_IT_next(&it); ){
    AST_AST* child = *it.node;
    if(!AST_is(child->type, expression))
      continue;
    AST_expression* expr = dpa_u_container_of(child, AST_expression, ast);
    infer_initial_expression_type(expr);
  }
  infer_expression_type_fixup(&expr);
}

AST_expression* parse_expression(struct token** start, struct token** end, AST_AST* scope_node, bool is_parentesized){
  struct scope* scope = AST_get_scope(scope_node);
  // Note: currently, we need to backtrack at most once, if an infix operator or EOF follows an infix operator
  // We only handle that special case
  int backtrack_i = 0;
  struct token** backtrack_token = start;
  AST_operator_binary* backtrack_op = 0;
  AST_expression* backtrack_top = 0;
  ///////
  AST_op_nothing root = {
    .operator_unary.operator.expression = {
      .ast.type = AST_T_op_nothing,
      .precedence = MAX_PRECEDENCE,
    },
  };
  AST_expr_terminator terminator = {
    .expression = {
      .ast = {
        .type = AST_T_expr_terminator,
        .parent = &root.operator_unary.operator.expression.ast,
      },
      .precedence = -1,
    },
  };
  root.operator_unary.input = &terminator.expression;
  AST_expression* top = &terminator.expression;
  int i;
  // printf("expression\n");
  struct token** t;
  for(t=start; t<end; t++){
    i = 0;
    if(0) backtrack: {
      i = backtrack_i;
      t = backtrack_token;
      top = backtrack_top;
      AST_replace(&backtrack_op->operator.expression.ast, &backtrack_op->input[0]->ast);
      free(backtrack_op);
      terminator.expression.ast.parent = 0;
      backtrack_op = 0;
      backtrack_i = 0;
    }
    AST_expression* value = 0;
    switch(t[0]->type){
      case TOKEN_BLOCK: {
        int tmp = 0;
        struct token_block* b = (struct token_block*)t[0];
        switch(b->block_type){
          case TOKEN_BLOCK_PARENTHESIS: { // ()
            struct token** tokens = dpa_u_list_data(&b->token_list);
            size_t size = dpa_u_list_length(&b->token_list);
            value = parse_expression(tokens, tokens+size, scope_node, true);
            if(!value){
              fprintf(stderr, "Failed to parse expression\n");
              exit(99);
            }
            if( AST_is(value->ast.type, incomplete_op_less_than_equal_or_function_type)
             && t+1<end && t[1]->type == TOKEN_BLOCK
             && (((struct token_block*)t[1])->block_type == TOKEN_BLOCK_BRACE_AUTO || ((struct token_block*)t[1])->block_type == TOKEN_BLOCK_BRACE_CODE)
            ){
              // Always treat `(a<=b){}` and `(a<=b) <{}` as function expressions. This intentially alters precedence
              // rules for this special case, something like `ft=(a<=b); ft {}&` will treat `{}` as a struct value literal
              // that is then copied with the copy operator, rather than a function a reference is taken of, which can
              // be written as `(ft {})&`. This could be not what was meant for an expression like `f (a<=b) {}` where
              // f is a function taking a boolean and returning a function which is called using a struct value, in that
              // case, use parentheses. It is impossible to handle both cases without some sort of syntactic disambiguation,
              // type / semantics based fixups are too late for significant structural changes.
              struct token_block* tb = (struct token_block*)t[1];
              t += 1;
              AST_op_function* fun = AST_new(op_function);
              fun->operator_unary.input = value;
              value->ast.parent = &fun->operator_unary.operator.expression.ast;
              value = &fun->operator_unary.operator.expression;
              AST_block_code* bc = (AST_block_code*)parse_block_declarative(&(AST_block_unknown){
                .block_declarative.block.ast.type = AST_T_block_unknown,
                .token_list  = dpa_u_list_data  (&tb->token_list),
                .token_count = dpa_u_list_length(&tb->token_list),
              }, AST_T_block_code);
              if(!bc){
                fprintf(stderr, "Failed to parse expression\n");
                exit(99);
              }
              fun->body = bc;
              bc->block_declarative.block.ast.parent = &fun->operator_unary.operator.expression.ast;
              bc->block_declarative.scope.parent_scope = scope_node;
              if(!scope->last){
                bc->block_declarative.scope.next = &bc->block_declarative.block.ast;
              }else{
                struct scope* last_scope = AST_get_scope(scope->last);
                bc->block_declarative.scope.next = last_scope->next;
                last_scope->next = &bc->block_declarative.block.ast;
              }
              scope->last = &bc->block_declarative.block.ast;
            }
          } break;
          case TOKEN_BLOCK_BRACKET: { // []
            // TODO: handle empty contents, used in array types of unknown size
            if(top == &terminator.expression){
              if(backtrack_i)
                goto backtrack;
              fprintf(stderr, "[] isn't valid here\n");
              exit(99);
            }
            struct token** tokens = dpa_u_list_data(&b->token_list);
            size_t size = dpa_u_list_length(&b->token_list);
            AST_op_subscript* sop = AST_new(op_subscript);
            AST_expression* expr = parse_expression(tokens, tokens+size, scope_node, false);
            insert_node_by_precedence(top, &sop->operator_binary.operator.expression, 0x0100);
            sop->operator_binary.input[1] = expr;
            expr->ast.parent = &sop->operator_binary.operator.expression.ast;
          }; break;
          {
            case TOKEN_BLOCK_BRACE_AUTO: tmp = 0;
            if(0) case TOKEN_BLOCK_BRACE_CODE: tmp = AST_T_block_code;
            if(0) case TOKEN_BLOCK_BRACE_TYPE: tmp = AST_T_block_struct_type;
            if(0) case TOKEN_BLOCK_BRACE_VALUE: tmp = AST_T_block_struct_value;
            // if(0) case TOKEN_BLOCK_BRACE_TEMPLATE: {}
            AST_block_unknown* ub = AST_new(block_unknown);
            ub->token_list  = dpa_u_list_data  (&b->token_list);
            ub->token_count = dpa_u_list_length(&b->token_list);
            AST_incomplete_block* iub = AST_new(incomplete_block);
            iub->block = ub;
            ub->block_declarative.block.ast.parent = &iub->expression.ast;
            iub->target_type = tmp;
            value = &iub->expression;
            ub->block_declarative.scope.parent_scope = scope_node;
            if(!scope->last){
              ub->block_declarative.scope.next = &ub->block_declarative.block.ast;
            }else{
              struct scope* last_scope = AST_get_scope(scope->last);
              ub->block_declarative.scope.next = last_scope->next;
              last_scope->next = &ub->block_declarative.block.ast;
            }
            scope->last = &ub->block_declarative.block.ast;
          } break;
        }
      }; break;
      case TOKEN_SPACE:
      case TOKEN_COMMENT: continue;
      case TOKEN_IDENTIFIER: {
        AST_named_constant* v = AST_new(named_constant);
        v->name = ((struct token_string*)t[0])->value;
        value = &v->expression;
      } break;
      case TOKEN_STRING: {
        AST_string_value* v = AST_new(string_value);
        v->value = ((struct token_string*)t[0])->value;
        value = &v->expression;
      }; break;
      case TOKEN_INTEGER: {
        AST_integer_value* v = AST_new(integer_value);
        mpz_init(v->value);
        mpz_set(v->value, ((struct token_integer*)t[0])->value);
        value = &v->expression;
      }; break;
      case TOKEN_CHARACTER: {
        // TODO
        continue;
      }; break;
      case TOKEN_KEYWORD:
      case TOKEN_OPERATOR: {
        const struct token_string*restrict ts = (struct token_string*)t[0];
        if(ts->id < opmeta_count && opmeta[ts->id].count){ // It's an operator
          const struct operator_parser_meta_list*restrict const metaops = &opmeta[ts->id];
          for(; i<metaops->count; i++){
            const struct operator_parser_meta*restrict const meta = &metaops->list[i];
            // const AST_M_type*const ast_meta = &ast_type_meta[meta->ast_type];
            if(!AST_is(meta->ast_type, operator)){
              fprintf(stderr, "BUG: Expected AST node type to be an AST_operator!\n");
              exit(99);
            }
            AST_operator* op = AST_new_g(meta->ast_type);
            op->expression.precedence = meta->precedence[1];
            if(meta->precedence[0] && meta->precedence[1]){ // infix operator
              if(top == &terminator.expression){
                free(op);
                continue;
              }
              AST_operator_binary* biop = dpa_u_container_of(op, AST_operator_binary, operator);
              backtrack_i = i + 1;
              backtrack_op = biop;
              backtrack_top = top;
              backtrack_token = t;
              biop->input[1] = &terminator.expression;
              insert_node_by_precedence(top, &op->expression, meta->precedence[0]);
              top = &terminator.expression;
              top->ast.parent = &op->expression.ast;
            }else if(meta->precedence[0]){ // suffix operator
              if(top == &terminator.expression){
                free(op);
                continue;
              }
              if(AST_is(op->expression.ast.type, incomplete_member_or_deref_cast)){
                if(t<end-1 && t[1]->type == TOKEN_IDENTIFIER){
                  for(; t<end-1; t+=2){
                    if(t[0]->type == TOKEN_OPERATOR && ((struct token_string*)t[0])->id == TOKEN_OP_DOT && t[1]->type == TOKEN_IDENTIFIER){
                      AST_incomplete_member_or_deref_cast* n = dpa_u_container_of(op, AST_incomplete_member_or_deref_cast, operator_unary.operator);
                      dpa_u_list_append(&n->children, 1, (struct token_string**)(t+1));
                    }else break;
                  }
                  t--;
                }else{
                  free(op);
                  continue;
                }
              }
              insert_node_by_precedence(top, &op->expression, meta->precedence[0]);
              if(ts->id == TOKEN_OP_LOGIC_AND){ // x&& -> x& &
                AST_operator_unary* op2 = AST_new_g(meta->ast_type);
                AST_replace(&op->expression.ast, &op2->operator.expression.ast);
                op2->input = &op->expression;
                op->expression.ast.parent = &op2->operator.expression.ast;
                op = &op2->operator;
              }
            }else if(meta->precedence[1]){ // prefix operator
              AST_operator_unary* uop = dpa_u_container_of(op, AST_operator_unary, operator);
              if(top == &terminator.expression){
                // insert_node_by_precedence(top, &op->expression, 0);
                AST_replace(&top->ast, &op->expression.ast);
              }else{
                value = &op->expression;
                if(terminator.expression.ast.parent){
                  fprintf(stderr, "BUG\n");
                  exit(99);
                }
              }
              uop->input = &terminator.expression;
              terminator.expression.ast.parent = &op->expression.ast;
            }
            goto op_found;
          }
          if(backtrack_i)
            goto backtrack;
          fprintf(stderr, "This kind of operator can not be used here.\n");
          exit(99);
          op_found:;
        }else{ // It's a keyword
          int tmp=0;
          switch(ts->id){
            {
              if(0) case KW_TYPE: tmp = CLASSIFIER_TYPE;
              if(0) case KW_MODIFIER: tmp = CLASSIFIER_MODIFIER;
              AST_classifier* classifier = AST_new(classifier);
              classifier->classifier = tmp;
              value = &classifier->expression;
            } break;
            case TOKEN_OP_QUESTION_MARK: {
              value = &AST_new(entity_unknown)->expression;
            } break;
            default: {
              fprintf(stderr, "%03zu:%03zu: Keyword not allowed here.\n", t[0]->line, t[0]->character);
              exit(99);
            }
          }
        }
      }; break;
    }
    if(!value)
      continue;
    value->precedence = 0;
    backtrack_i = 0;
    if(top == &terminator.expression){
      AST_replace(&top->ast, &value->ast);
      top = value;
    }else{
      // expr expr, first expr likely to be a type or function
      AST_incomplete_expression_application* expr;
      {
        AST_expression* left_child = find_node_to_insert_above_by_precedence(top, 0x0200);
        if(AST_is(left_child->ast.type, incomplete_expression_application)){
          expr = dpa_u_container_of(left_child, AST_incomplete_expression_application, operator.expression);
        }else{
          expr = AST_new(incomplete_expression_application);
          AST_replace(&left_child->ast, &expr->operator.expression.ast);
          dpa_u_list_append(&expr->children, 1, &left_child);
          left_child->ast.parent = &expr->operator.expression.ast;
        }
      }
      expr->operator.expression.precedence = 0x0200;
      dpa_u_list_append(&expr->children, 1, &value);
      value->ast.parent = &expr->operator.expression.ast;
      if(terminator.expression.ast.parent){
        top = &terminator.expression;
      }else{
        top = value;
      }
    }
  }
  // printf("-----------------\n");
  if(terminator.expression.ast.parent){
    if(backtrack_i)
      goto backtrack;
    fprintf(stderr, "top.parent is still set, operator lacks value!\n");
    return 0;
  }
  if(is_parentesized)
    root.operator_unary.input->is_parentesized = is_parentesized;
  infer_initial_expression_type(root.operator_unary.input); // Note: this may change root.operator_unary.input!!!
  AST_expression* bottom = root.operator_unary.input;
  bottom->ast.parent = 0;
  return bottom;
}

// struct declaration_specifier

bool parse_declaration_specifier(struct token*** pit, struct token** end, struct declaration_specifier* ret){
  struct declaration_specifier s = {0};
  struct token** it = *pit;
  for(; it<end; it++){
    if(token_is_keyword(it[0], KW(KW_EXTERN))){
      if(s.visibility) goto error;
      s.visibility = VISIBILITY_EXTERNAL;
    }else if(token_is_keyword(it[0], KW(KW_GLOBAL))){
      if(s.visibility) goto error;
      s.visibility = VISIBILITY_GLOBAL;
    }else if(token_is_keyword(it[0], KW(KW_MODULE))){
      if(s.visibility) goto error;
      s.visibility = VISIBILITY_MODULE;
    }else if(token_is_keyword(it[0], KW(KW_LOCAL))){
      if(s.visibility) goto error;
      s.visibility = VISIBILITY_LOCAL;
    }else if(token_is_keyword(it[0], KW(KW_INLINE))){
      if(s.is_inline) goto error;
      s.is_inline = true;
    }else break;
  }
  *pit = it;
  *ret = s;
  return true;
error:
  fprintf(stderr, "invalid or dublicate declaration specifiers\n");
  return false;
}

AST_statement* parse_declaration(struct token*** pit, struct token** end, AST_block_declarative* b){
  const enum AST_node_type type = b->block.ast.type;
  struct token** it = *pit;
  struct declaration_specifier s = {0};
  if(!parse_declaration_specifier(&it, end, &s))
    return 0;
  if(AST_is(type, block_code) && !s.visibility)
    return 0; // Visibility is mandatory in a code block
  if(AST_is(type, block_struct_type) && s.visibility)
    return 0; // Declarations in a struct type literal mustn't have a visibility specified
  if(AST_is(type, block_struct_value) && s.visibility)
    return 0; // Declarations in a struct value literal mustn't have a visibility specified
  if(end-it < 3)
    return 0;
  if(it[0]->type != TOKEN_IDENTIFIER || !token_is_operator(it[1], OP(TOKEN_OP_DEFINE)))
    return 0;
  dpa_u_a_bo_unique_t name = ((const struct token_string*)*it)->value;
  it += 2;
  bool consume_delimiter = false;
  struct token** expr_start = it;
  for(; it<end; it++){
    if(token_is_operator(it[0], OP(TOKEN_OP_SEMICOLON))){
      consume_delimiter = true;
      break;
    }
  }
  AST_expression* expr = parse_expression(expr_start, it, &b->block.ast, false);
  if(!expr)
    return 0;
  AST_declaration* dec = AST_new(declaration);
  dec->statement.ast.parent = &b->block.ast;
  dec->name = name;
  dec->expression = expr;
  expr->ast.parent = &dec->statement.ast;
  dec->specifier = s;
  *pit = it + consume_delimiter;
  return &dec->statement;
}

AST_statement* parse_expression_statement(struct token*** pit, struct token** end, AST_block_declarative* b){
  struct token** it = *pit;
  bool consume_delimiter = false;
  struct token** expr_start = it;
  for(; it<end; it++){
    if(token_is_operator(it[0], OP(TOKEN_OP_SEMICOLON))){
      consume_delimiter = true;
      break;
    }
  }
  AST_expression* expr = parse_expression(expr_start, it, &b->block.ast, false);
  if(!expr)
    return 0;
  AST_statement_expression* se = AST_new(statement_expression);
  se->statement.ast.parent = &b->block.ast;
  se->expression = expr;
  expr->ast.parent = &se->statement.ast;
  *pit = it + consume_delimiter;
  return &se->statement;
}

AST_statement* parse_statement(struct token*** pit, struct token** end, AST_block_declarative* b){
  const enum AST_node_type type = b->block.ast.type;
  struct token** it = *pit;
  if(AST_is(type, block_code)){
    if(token_is_identifier(it[0], KW(KW_WHILE))){
      puts("while");
    }else if(token_is_identifier(it[0], KW(KW_FOR))){
      puts("for");
    }else if(token_is_identifier(it[0], KW(KW_IF))){
      puts("if");
    }
  }
  AST_statement* s = parse_declaration(pit, end, b);
  if(!s) if(AST_is(type, block_struct_value) || AST_is(type, block_code))
    s = parse_expression_statement(pit, end, b);
  if(s) return s;
  print_token(*it, 0);
  it++;
  *pit = it;
  return 0;
}

void parse_child_blocks(struct scope* parent){
  if(!parent->last)
    return;
  AST_AST** it = &parent->last;
  for(bool last = false; !last; ){
    it = &AST_get_scope(*it)->next;
    last = *it == parent->last;
    if(AST_is((*it)->type, block_unknown)){
      AST_block_unknown* bu = dpa_u_container_of(*it, AST_block_unknown, block_declarative.block.ast);
      enum AST_node_type target_type = 0;
      if(AST_is(bu->block_declarative.block.ast.parent->type, incomplete_block)){
        AST_incomplete_block* ib = dpa_u_container_of(bu->block_declarative.block.ast.parent, AST_incomplete_block, expression.ast);
        target_type = ib->target_type;
      }
      if(!target_type)
        continue;
      AST_block* block = parse_block_declarative(bu, target_type);
      if(!block){
        // TODO: returrn error
        continue;
      }
      if(last)
        parent->last = &block->ast;
      *it = &block->ast;
      ((AST_block_declarative*) block)->scope.next = bu->block_declarative.scope.next;
      free(bu);

      if(AST_is(block->ast.parent->type, incomplete_block)){
        // AST_block_code
        // AST_block_dataflow
        switch(block->ast.type){
          case AST_T_block_struct_type: {
            AST_struct_type* pt = AST_new(struct_type);
            pt->block = (void*)block;
            AST_AST* old = block->ast.parent;
            block->ast.parent = &pt->expression.ast;
            AST_replace(old, &pt->expression.ast);
            free(old);
          }; break;
          case AST_T_block_struct_value: {
            AST_struct_value* pt = AST_new(struct_value);
            pt->block = (void*)block;
            AST_AST* old = block->ast.parent;
            block->ast.parent = &pt->expression.ast;
            AST_replace(old, &pt->expression.ast);
            free(old);
          }; break;
          default: break;
        }
      }
    }
  }
}

AST_block* parse_block_declarative(AST_block_unknown* ub, enum AST_node_type type){
  if(!(AST_is(type, block_module)
    || AST_is(type, block_struct_type)
    || AST_is(type, block_struct_value)
    || AST_is(type, block_code)
  )) return 0;
  AST_block_declarative* b = AST_new_g(type);
  b->block.ast.parent = ub->block_declarative.block.ast.parent;
  struct scope* scope = AST_get_scope(&b->block.ast);
  for(AST_AST* it=b->block.ast.parent; it; it=it->parent){
    if(!AST_get_scope(it))
      continue;
    scope->parent_scope = it;
    break;
  }
  b->block.ast.type = type;
  struct token**const end = ub->token_list + ub->token_count;
  struct token** it = ub->token_list;
  while(it < end){
    AST_statement* s = parse_statement(&it, end, b);
    if(!s){
      // goto error; // TODO
      continue;
    }
    if(AST_is(s->ast.type, declaration)){
      AST_declaration* dec = dpa_u_container_of(s, AST_declaration, statement);
      dpa_u_map_set(&b->scope.map, dec->name, dec);
    }
    dpa_u_list_append(&b->declarations, 1, &s);
  }
  AST_replace(&ub->block_declarative.block.ast, &b->block.ast);
  parse_child_blocks(&b->scope);
  return &b->block;
}

bool parse(struct lexer* lex, struct parser* result){
  AST_block_unknown block = {
    .block_declarative.block.ast.type = AST_T_block_unknown,
    .token_list  = dpa_u_list_data  (&lex->block.token_list),
    .token_count = dpa_u_list_length(&lex->block.token_list),
  };
  AST_block* module_block = parse_block_declarative(&block, AST_T_block_module);
  if(!module_block)
    goto error;
  result->ast = &module_block->ast;
  return true;
error:
  return false;
}
