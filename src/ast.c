#include <ast.h>
#include <tokenizer.h>
#include <dpa/utils/bo.h>

bool AST_IT_next(AST_IT*restrict it, bool skip_null){
  if(!it) return false;
next:
  bool n = false;
  switch(it->type){
    if(0)
      case E_AST_M_member:
      case E_AST_M_list:
    {
      if(it->node+1 < it->it.end){
        it->node += 1;
        n = true;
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
    if(n){
      if(skip_null && !*it->node)
        goto next;
      return true;
    }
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
    const AST_M_child* child = &meta->children[it->child-1];
    void* entry = ((char*)it->ast) + child->offset;
    const enum AST_M_child_type type = child->type;
    it->type = type;
    switch(type){
      case E_AST_M_member: {
        it->node = entry;
        it->it.end = (AST_AST**)entry + child->count;
      } break;
      case E_AST_M_list: {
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
      case E_AST_M_map_llu:
        it->entry = entry;
        memset(&it->it, 0, sizeof(it->it));
        goto next;
    }
    if(it->node < it->it.end){
      if(skip_null && !*it->node)
        goto next;
      return true;
    }
  }
}

void print_ast_node_member(const AST_AST* ast, int indent, const AST_M_child* child){
  if(!ast){
    printf("%*snull", indent, "");
  }else{
    const AST_M_type* meta = &ast_type_meta[ast->type];
    printf("%*s%s", indent, "", meta->name);
  }
  if(child){
    printf(" : %s", child->name);
  }
  if(ast) switch(ast->type){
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
    default: break;
  }
  puts("");
}

void print_ast_node(const AST_AST* ast, int indent){
  print_ast_node_member(ast, indent, 0);
}

void print_ast_tree_sub(const AST_AST* ast, int indent, const AST_M_child* child, bool skip_null){
  print_ast_node_member(ast, indent, child);
  AST_IT it = {.ast=ast};
  while(AST_IT_next(&it, skip_null)){
    const AST_M_type* meta = &ast_type_meta[ast->type];
    const AST_M_child* child = &meta->children[it.child-1];
    print_ast_tree_sub(*it.node, indent+2, child, skip_null);
  }
}

void print_ast_tree(const AST_AST* ast, int indent){
  print_ast_tree_sub(ast, indent, 0, true);
}
