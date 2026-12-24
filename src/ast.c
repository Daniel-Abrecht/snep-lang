#include <ast.h>
#include <tokenizer.h>
#include <dpa/utils/bo.h>

extern struct scope* AST_get_scope(AST_AST* ast);
extern AST_AST* scope_get_next(struct scope* s);

bool AST_IT_next(AST_IT*restrict it){
  if(!it) return false;
next:
  switch(it->type){
    if(0)
      case E_AST_M_member:
      case E_AST_M_list:
    {
      if(it->node+1 < it->it.end){
        it->node += 1;
      }else{
        break;
      }
    }
    if(0){
#define C(X) \
      if(0) case E_AST_M_map_ ## X : { \
        if(!dpa_u_map_it_next((dpa_u_map_ ## X ## _t *)it->entry, &it->it.map_ ## X)) \
          break; \
        it->node = (AST_AST**)&dpa_u_map_it_value((dpa_u_map_ ## X ## _t *)it->entry, &it->it.map_ ## X).ptr; \
      }
      C(string) C(pointer)
      C(uc) C(us) C(u) C(lu) C(llu)
#undef C
    }
    if((it->flags & AST_IT_F_NO_NULL) && !*it->node)
      goto next;
    return true;
  }
  if(!it->ast) return false;
  enum AST_node_type type = it->ast->type;
  if(type < AST_S_AST || type > AST_E_AST)
    return false;
  while(true){
    it->child += 1;
    const AST_M_type* meta = &ast_type_meta[type];
    if(it->child > meta->children_count){
      it->child = 0;
      return false;
    }
    const AST_M_field* child = &meta->children[it->child-1];
    void* entry = ((char*)it->ast) + child->offset;
    const enum AST_M_field_type type = child->type;
    if(!child->is_child && !(it->flags & AST_IT_F_NON_CHILDREN))
      continue;
    it->entry = entry;
    it->type = type;
    switch(type){
      case E_AST_M_member: {
        if(it->flags & AST_IT_F_NO_MEMBER)
          continue;
        it->node = entry;
        it->it.end = (AST_AST**)entry + child->count;
      } break;
      case E_AST_M_list: {
        if(it->flags & AST_IT_F_NO_LIST)
          continue;
        dpa_u_list(AST_AST*)* list = entry;
        it->node = dpa_u_list_data(list);
        it->it.end = it->node + dpa_u_list_length(list);
      } break;
      case E_AST_M_map_string:
      case E_AST_M_map_pointer:
      case E_AST_M_map_uc:
      case E_AST_M_map_us:
      case E_AST_M_map_u:
      case E_AST_M_map_lu:
      case E_AST_M_map_llu: {
        if(it->flags & AST_IT_F_NO_MAP)
          continue;
        memset(&it->it, 0, sizeof(it->it));
      } goto next;
    }
    if(it->node < it->it.end){
      if((it->flags & AST_IT_F_NO_NULL) && !*it->node)
        goto next;
      return true;
    }
  }
}

void print_inference_flags(int flags){
  bool first = true;
  if(flags & VRIF_VALUE_MASK){
    first = false;
    printf("V");
  }
  if((flags & VRIF_VALUE_MASK) == VRIF_VALUE_MASK){
    printf("*");
  }else{
    if((flags & VRIF_VALUE_NUMERIC_MASK) == VRIF_VALUE_NUMERIC_MASK){
      printf("N");
    }else{
      if(flags & VRIF_VALUE_IS_INTEGER) printf("I");
      if(flags & VRIF_VALUE_IS_FLOAT) printf("F");
    }
    if(flags & VRIF_VALUE_IS_POINTER) printf("P");
    if(flags & VRIF_VALUE_IS_RANGE) printf("R");
    if(flags & VRIF_VALUE_IS_ARRAY) printf("A");
    if(flags & VRIF_VALUE_IS_OBJECT) printf("O");
    if(flags & VRIF_VALUE_IS_ROUTINE) printf("^");
  }
  if(flags & VRIF_TYPE_MASK){
    printf(&" T"[first]);
    first = false;
  }
  if((flags & VRIF_TYPE_MASK) == VRIF_TYPE_MASK){
    printf("*");
  }else{
    if((flags & VRIF_TYPE_NUMERIC_MASK) == VRIF_TYPE_NUMERIC_MASK){
      printf("N");
    }else{
      if(flags & VRIF_TYPE_IS_INTEGER) printf("I");
      if(flags & VRIF_TYPE_IS_FLOAT) printf("F");
    }
    if(flags & VRIF_TYPE_IS_POINTER) printf("P");
    if(flags & VRIF_TYPE_IS_RANGE) printf("R");
    if(flags & VRIF_TYPE_IS_ARRAY) printf("A");
    if(flags & VRIF_TYPE_IS_OBJECT) printf("O");
    if(flags & VRIF_TYPE_IS_ROUTINE) printf("^");
  }
  if(flags & VRIF_CLASSIFIER_MASK){ printf(&" C"[first]); first = false; }
  if(flags & VRIF_MODIFIER_MASK){ printf(&" M"[first]); first = false; }
}

void print_ast_node(const AST_AST* ast, int indent){
  if(!ast){
    printf("null");
  }else{
    const AST_M_type* meta = &ast_type_meta[ast->type];
    printf("\x1B[1m%s\x1B[0m \x1B[90m(%p)\x1B[0m", meta->name, (void*)ast);
  }
  if(ast){
    if(AST_is(ast->type, expression)){
      const AST_expression* expr = dpa_u_container_of(ast, const AST_expression, ast);
      if(expr->result_type.is_resolved){
        printf(" <>");
      }else{
        printf(" <");
        print_inference_flags(expr->result_type.inference.inference_flags);
        printf(">");
      }
    }
    switch(ast->type){
      case AST_T_declaration: {
        dpa_u_bo_t bo = dpa_u_to_bo(((AST_declaration*)ast)->name);
        printf(" `%.*s`", (int)bo.size, (char*)bo.data);
      } break;
      case AST_T_integer_value: {
        gmp_printf(" %Zd", ((AST_integer_value*)ast)->value);
      } break;
      case AST_T_incomplete_member_or_deref_cast: {
        AST_incomplete_member_or_deref_cast* node = (AST_incomplete_member_or_deref_cast*)ast;
        size_t n = dpa_u_list_length(&node->children);
        struct token_string** t = dpa_u_list_data(&node->children);
        for(size_t i=0; i<n; i++){
          dpa_u_bo_t bo = dpa_u_to_bo(t[i]->value);
          printf("%c%.*s", i?'.':' ', (int)bo.size, (char*)bo.data);
        }
      } break;
      case AST_T_named_constant: {
        dpa_u_bo_t bo = dpa_u_to_bo(((AST_named_constant*)ast)->name);
        printf(" %.*s", (int)bo.size, (char*)bo.data);
      } break;
      case AST_T_string_value: {
        dpa_u_bo_t bo = dpa_u_to_bo(((AST_string_value*)ast)->value);
        printf(" `%.*s`", (int)bo.size, (char*)bo.data);
      } break;
      case AST_T_classifier: {
        AST_classifier* classifier = (AST_classifier*)ast;
        const char* s = 0;
        switch(classifier->classifier){
          case CLASSIFIER_TYPE    : s = "type"; break;
          case CLASSIFIER_MODIFIER: s = "modifier"; break;
        }
        printf(" %s", s);
      } break;
      case AST_T_incomplete_block: {
        const AST_incomplete_block* ib = dpa_u_container_of(ast, const AST_incomplete_block, expression.ast);
        if(ib->target_type)
          printf(" as %s", ast_type_meta[ib->target_type].name);
      } break;
      default: break;
    }
  }
  puts("");
}

void print_ast_tree_sub(const AST_AST* ast, int indent, enum ast_it_flags flags){
  print_ast_node(ast, indent);
  AST_IT it = {.ast=ast, .flags=flags};
  const AST_M_field* last_child = 0;
  int steps = 0;
  while(AST_IT_next(&it)){
    const AST_M_type* meta = &ast_type_meta[ast->type];
    const AST_M_field* child = &meta->children[it.child-1];
    if(!child->is_child && child->offset == offsetof(AST_AST, parent))
      continue;
    const bool new_child = last_child != child;
    last_child = child;
    if(new_child){
      printf("%*s\x1B[92;1m.%s\x1B[0m", indent+2, "", child->name);
      steps = 2;
      if(child->count > 1 || it.type != E_AST_M_member){
        printf("\n%*s", indent+4, "");
        steps = 4;
      }else{
        printf(" : ");
      }
    }else{
      printf("%*s", indent+steps, "");
    }
    switch(it.type){
      case E_AST_M_member:
      case E_AST_M_list:
        break;
      case E_AST_M_map_string: {
        dpa_u_bo_t bo = dpa_u_to_bo(dpa_u_map_it_get_key((dpa_u_map_string_t*)it.entry, &it.it.map_string));
        printf("\x1B[93;1m`%.*s`\x1B[0m -> ", (int)bo.size, (char*)bo.data);
      } break;
      case E_AST_M_map_pointer: {
        void* x = dpa_u_map_it_get_key((dpa_u_map_pointer_t*)it.entry, &it.it.map_pointer);
        printf("\x1B[36;1m%p\x1B[0m -> ", x);
      } break;
      case E_AST_M_map_uc: {
        unsigned x = dpa_u_map_it_get_key((dpa_u_map_uc_t*)it.entry, &it.it.map_uc);
        printf("\x1B[96;1m%u\x1B[0m -> ", x);
      } break;
      case E_AST_M_map_us: {
        unsigned x = dpa_u_map_it_get_key((dpa_u_map_us_t*)it.entry, &it.it.map_us);
        printf("\x1B[96;1m%u\x1B[0m -> ", x);
      } break;
      case E_AST_M_map_u: {
        unsigned x = dpa_u_map_it_get_key((dpa_u_map_u_t*)it.entry, &it.it.map_u);
        printf("\x1B[96;1m%u\x1B[0m -> ", x);
      } break;
      case E_AST_M_map_lu: {
        long unsigned x = dpa_u_map_it_get_key((dpa_u_map_lu_t*)it.entry, &it.it.map_lu);
        printf("\x1B[96;1m%lu\x1B[0m -> ", x);
      } break;
      case E_AST_M_map_llu: {
        long long unsigned x = dpa_u_map_it_get_key((dpa_u_map_llu_t*)it.entry, &it.it.map_llu);
        printf("\x1B[96;1m%llu\x1B[0m -> ", x);
      } break;
    }
    if(child->is_child){
      print_ast_tree_sub(*it.node, indent+steps, flags);
      if(ast != it.node[0]->parent)
        printf("\x1B[31m%*s.parent = %p but expected %p\x1B[0m\n", indent+steps+2, "", (void*)it.node[0]->parent, (void*)ast);
    }else{
      printf("*%s (%p)\n", ast_type_meta[it.node[0]->type].name, (void*)*it.node);
    }
  }
}

void print_ast_tree(const AST_AST* ast, int indent){
  print_ast_tree_sub(ast, indent, AST_IT_F_NO_NULL|AST_IT_F_NON_CHILDREN);
}
