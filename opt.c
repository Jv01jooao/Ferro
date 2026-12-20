#include "chibicc.h"

// ========================================================================
// Optimization Passes: Constant Folding, Dead Code Elimination, TCO
// ========================================================================

// Forward declarations
static Node *fold_node(Node *node);
static bool is_safe_const_node(Node *node);
static Node *new_num_const(int64_t val, Type *ty, Token *tok);
static Node *new_flonum_const(double val, Type *ty, Token *tok);
static void dce_block(Node **body_ptr);
static Node *try_fold_binop(Node *node);
static Node *try_fold_unop(Node *node);
static Node *try_fold_cond(Node *node);
static Node *try_fold_cast(Node *node);
static int64_t eval_const_int(Node *node);
static double eval_const_float(Node *node);
static bool is_terminating_stmt(Node *node);

// ========================================================================
// Constant Folding
// ========================================================================

// Check if a node is a SAFE compile-time constant (no side effects, no UB risk)
static bool is_safe_const_node(Node *node) {
  if (!node) return false;
  switch (node->kind) {
    case ND_NUM:
      return true;
    case ND_CAST:
      return is_safe_const_node(node->lhs);
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV:
    case ND_NEG: case ND_MOD: case ND_BITAND: case ND_BITOR:
    case ND_BITXOR: case ND_SHL: case ND_SHR:
    case ND_EQ: case ND_NE: case ND_LT: case ND_LE:
    case ND_NOT: case ND_BITNOT: case ND_LOGAND: case ND_LOGOR:
    case ND_COND:
      return is_safe_const_node(node->lhs) && (!node->rhs || is_safe_const_node(node->rhs));
    default:
      return false;
  }
}

// Evaluate constant integer expression (assumes is_safe_const_node passed)
static int64_t eval_const_int(Node *node) {
  if (!node) return 0;
  switch (node->kind) {
    case ND_NUM: return node->val;
    case ND_CAST: return eval_const_int(node->lhs);
    case ND_NEG: return -eval_const_int(node->lhs);
    case ND_ADD: return eval_const_int(node->lhs) + eval_const_int(node->rhs);
    case ND_SUB: return eval_const_int(node->lhs) - eval_const_int(node->rhs);
    case ND_MUL: return eval_const_int(node->lhs) * eval_const_int(node->rhs);
    case ND_DIV: {
      int64_t rhs = eval_const_int(node->rhs);
      return rhs != 0 ? eval_const_int(node->lhs) / rhs : 0; // Guard div by zero
    }
    case ND_MOD: {
      int64_t rhs = eval_const_int(node->rhs);
      return rhs != 0 ? eval_const_int(node->lhs) % rhs : 0;
    }
    case ND_BITAND: return eval_const_int(node->lhs) & eval_const_int(node->rhs);
    case ND_BITOR: return eval_const_int(node->lhs) | eval_const_int(node->rhs);
    case ND_BITXOR: return eval_const_int(node->lhs) ^ eval_const_int(node->rhs);
    case ND_SHL: return eval_const_int(node->lhs) << eval_const_int(node->rhs);
    case ND_SHR:
      if (node->ty->is_unsigned)
        return (uint64_t)eval_const_int(node->lhs) >> eval_const_int(node->rhs);
      return eval_const_int(node->lhs) >> eval_const_int(node->rhs);
    case ND_EQ: return eval_const_int(node->lhs) == eval_const_int(node->rhs);
    case ND_NE: return eval_const_int(node->lhs) != eval_const_int(node->rhs);
    case ND_LT:
      if (node->ty->is_unsigned)
        return (uint64_t)eval_const_int(node->lhs) < eval_const_int(node->rhs);
      return eval_const_int(node->lhs) < eval_const_int(node->rhs);
    case ND_LE:
      if (node->ty->is_unsigned)
        return (uint64_t)eval_const_int(node->lhs) <= eval_const_int(node->rhs);
      return eval_const_int(node->lhs) <= eval_const_int(node->rhs);
    case ND_NOT: return !eval_const_int(node->lhs);
    case ND_BITNOT: return ~eval_const_int(node->lhs);
    case ND_LOGAND: return eval_const_int(node->lhs) && eval_const_int(node->rhs);
    case ND_LOGOR: return eval_const_int(node->lhs) || eval_const_int(node->rhs);
    case ND_COND:
      return eval_const_int(node->cond) ? eval_const_int(node->then) : eval_const_int(node->els);
    default: return 0;
  }
}

static double eval_const_float(Node *node) {
  if (!node) return 0;
  switch (node->kind) {
    case ND_NUM: return node->fval;
    case ND_CAST: return eval_const_float(node->lhs);
    case ND_NEG: return -eval_const_float(node->lhs);
    case ND_ADD: return eval_const_float(node->lhs) + eval_const_float(node->rhs);
    case ND_SUB: return eval_const_float(node->lhs) - eval_const_float(node->rhs);
    case ND_MUL: return eval_const_float(node->lhs) * eval_const_float(node->rhs);
    case ND_DIV: {
      double rhs = eval_const_float(node->rhs);
      return rhs != 0.0 ? eval_const_float(node->lhs) / rhs : 0.0;
    }
    case ND_COND:
      return eval_const_float(node->cond) ? eval_const_float(node->then) : eval_const_float(node->els);
    default: return 0;
  }
}

static Node *new_num_const(int64_t val, Type *ty, Token *tok) {
  Node *node = calloc(1, sizeof(Node));
  node->kind = ND_NUM;
  node->tok = tok;
  node->val = val;
  node->ty = ty;
  return node;
}

static Node *new_flonum_const(double val, Type *ty, Token *tok) {
  Node *node = calloc(1, sizeof(Node));
  node->kind = ND_NUM;
  node->tok = tok;
  node->fval = val;
  node->ty = ty;
  return node;
}

static Node *try_fold_binop(Node *node) {
  if (!is_safe_const_node(node->lhs) || !is_safe_const_node(node->rhs)) return NULL;

  if (is_flonum(node->ty)) {
    double val = 0;
    switch (node->kind) {
      case ND_ADD: val = eval_const_float(node->lhs) + eval_const_float(node->rhs); break;
      case ND_SUB: val = eval_const_float(node->lhs) - eval_const_float(node->rhs); break;
      case ND_MUL: val = eval_const_float(node->lhs) * eval_const_float(node->rhs); break;
      case ND_DIV: {
        double rhs = eval_const_float(node->rhs);
        val = rhs != 0.0 ? eval_const_float(node->lhs) / rhs : 0.0;
        break;
      }
      case ND_EQ: val = eval_const_float(node->lhs) == eval_const_float(node->rhs); break;
      case ND_NE: val = eval_const_float(node->lhs) != eval_const_float(node->rhs); break;
      case ND_LT: val = eval_const_float(node->lhs) < eval_const_float(node->rhs); break;
      case ND_LE: val = eval_const_float(node->lhs) <= eval_const_float(node->rhs); break;
      default: return NULL;
    }
    return new_flonum_const(val, node->ty, node->tok);
  }

  int64_t val = 0;
  switch (node->kind) {
    case ND_ADD: val = eval_const_int(node->lhs) + eval_const_int(node->rhs); break;
    case ND_SUB: val = eval_const_int(node->lhs) - eval_const_int(node->rhs); break;
    case ND_MUL: val = eval_const_int(node->lhs) * eval_const_int(node->rhs); break;
    case ND_DIV: {
      int64_t rhs = eval_const_int(node->rhs);
      val = rhs != 0 ? eval_const_int(node->lhs) / rhs : 0;
      break;
    }
    case ND_MOD: {
      int64_t rhs = eval_const_int(node->rhs);
      val = rhs != 0 ? eval_const_int(node->lhs) % rhs : 0;
      break;
    }
    case ND_BITAND: val = eval_const_int(node->lhs) & eval_const_int(node->rhs); break;
    case ND_BITOR: val = eval_const_int(node->lhs) | eval_const_int(node->rhs); break;
    case ND_BITXOR: val = eval_const_int(node->lhs) ^ eval_const_int(node->rhs); break;
    case ND_SHL: val = eval_const_int(node->lhs) << eval_const_int(node->rhs); break;
    case ND_SHR:
      if (node->ty->is_unsigned)
        val = (uint64_t)eval_const_int(node->lhs) >> eval_const_int(node->rhs);
      else
        val = eval_const_int(node->lhs) >> eval_const_int(node->rhs);
      break;
    case ND_EQ: val = eval_const_int(node->lhs) == eval_const_int(node->rhs); break;
    case ND_NE: val = eval_const_int(node->lhs) != eval_const_int(node->rhs); break;
    case ND_LT:
      if (node->ty->is_unsigned)
        val = (uint64_t)eval_const_int(node->lhs) < eval_const_int(node->rhs);
      else
        val = eval_const_int(node->lhs) < eval_const_int(node->rhs);
      break;
    case ND_LE:
      if (node->ty->is_unsigned)
        val = (uint64_t)eval_const_int(node->lhs) <= eval_const_int(node->rhs);
      else
        val = eval_const_int(node->lhs) <= eval_const_int(node->rhs);
      break;
    case ND_LOGAND: val = eval_const_int(node->lhs) && eval_const_int(node->rhs); break;
    case ND_LOGOR: val = eval_const_int(node->lhs) || eval_const_int(node->rhs); break;
    default: return NULL;
  }
  return new_num_const(val, node->ty, node->tok);
}

static Node *try_fold_unop(Node *node) {
  if (!is_safe_const_node(node->lhs)) return NULL;

  if (is_flonum(node->ty)) {
    double val = 0;
    switch (node->kind) {
      case ND_NEG: val = -eval_const_float(node->lhs); break;
      default: return NULL;
    }
    return new_flonum_const(val, node->ty, node->tok);
  }

  int64_t val = 0;
  switch (node->kind) {
    case ND_NEG: val = -eval_const_int(node->lhs); break;
    case ND_NOT: val = !eval_const_int(node->lhs); break;
    case ND_BITNOT: val = ~eval_const_int(node->lhs); break;
    default: return NULL;
  }
  return new_num_const(val, node->ty, node->tok);
}

static Node *try_fold_cond(Node *node) {
  if (!is_safe_const_node(node->cond)) return NULL;
  int64_t cond_val = eval_const_int(node->cond);
  Node *chosen = cond_val ? node->then : node->els;
  if (!chosen) return new_num_const(0, node->ty, node->tok);
  // Only fold if chosen branch is also a safe constant
  if (is_safe_const_node(chosen)) {
    if (is_flonum(node->ty)) {
      double val = eval_const_float(chosen);
      return new_flonum_const(val, node->ty, node->tok);
    }
    int64_t val = eval_const_int(chosen);
    return new_num_const(val, node->ty, node->tok);
  }
  return node; // Keep original if can't fully fold
}

static Node *try_fold_cast(Node *node) {
  if (!is_safe_const_node(node->lhs)) return NULL;

  if (is_flonum(node->ty)) {
    double val = eval_const_float(node->lhs);
    return new_flonum_const(val, node->ty, node->tok);
  }
  int64_t val = eval_const_int(node->lhs);
  // Apply truncation based on target type size
  switch (node->ty->size) {
    case 1: val = node->ty->is_unsigned ? (uint8_t)val : (int8_t)val; break;
    case 2: val = node->ty->is_unsigned ? (uint16_t)val : (int16_t)val; break;
    case 4: val = node->ty->is_unsigned ? (uint32_t)val : (int32_t)val; break;
  }
  return new_num_const(val, node->ty, node->tok);
}

// Main constant folding function - recursively folds all nodes
static Node *fold_node(Node *node) {
  if (!node) return NULL;

  // First fold children
  node->lhs = fold_node(node->lhs);
  node->rhs = fold_node(node->rhs);
  node->cond = fold_node(node->cond);
  node->then = fold_node(node->then);
  node->els = fold_node(node->els);
  node->init = fold_node(node->init);
  node->inc = fold_node(node->inc);

  // Fold block body
  Node *new_body = node->body;
  Node **tail = &new_body;
  for (Node *n = node->body; n; n = n->next) {
    *tail = fold_node(n);
    if (*tail)
      tail = &(*tail)->next;
  }
  node->body = new_body;

  // Try to fold this node. If folding is not possible, keep the original node.
  Node *folded = NULL;
  switch (node->kind) {
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV:
    case ND_MOD: case ND_BITAND: case ND_BITOR: case ND_BITXOR:
    case ND_SHL: case ND_SHR:
    case ND_EQ: case ND_NE: case ND_LT: case ND_LE:
    case ND_LOGAND: case ND_LOGOR:
      folded = try_fold_binop(node);
      break;
    case ND_NEG: case ND_NOT: case ND_BITNOT:
      folded = try_fold_unop(node);
      break;
    case ND_COND:
      folded = try_fold_cond(node);
      break;
    case ND_CAST:
      folded = try_fold_cast(node);
      break;
    default:
      break;
  }
  return folded ? folded : node;
}

// ========================================================================
// Dead Code Elimination
// ========================================================================

static bool is_terminating_stmt(Node *node) {
  if (!node) return false;
  switch (node->kind) {
    case ND_RETURN:
    case ND_BREAK:
    case ND_CONTINUE:
    case ND_GOTO:
      return true;
    default:
      return false;
  }
}

// Remove dead code within a block (statements after terminating statements)
static void dce_block(Node **body_ptr) {
  if (!body_ptr || !*body_ptr) return;

  Node head = {};
  Node *cur = &head;
  bool unreachable = false;

  for (Node *n = *body_ptr; n; n = n->next) {
    if (unreachable) {
      // Skip dead code
      continue;
    }
    // Recurse into compound statements
    if (n->kind == ND_BLOCK) {
      dce_block(&n->body);
    } else if (n->kind == ND_IF) {
      if (n->then) dce_block(&n->then->body);
      if (n->els) dce_block(&n->els->body);
    } else if (n->kind == ND_FOR || n->kind == ND_DO) {
      if (n->body) dce_block(&n->body);
    }
    cur = cur->next = n;
    if (is_terminating_stmt(n)) {
      unreachable = true;
    }
  }
  cur->next = NULL;
  *body_ptr = head.next;
}

// ========================================================================
// Tail Call Optimization (TCO)
// ========================================================================

// Check if a function call is a tail call candidate (self-recursion in return)
static void mark_tail_calls(Node *node, Obj *current_fn) {
  if (!node) return;

  // Check for return funcall in tail position.
  // The Ferro parser wraps the returned expression in an implicit cast, so
  // look through casts to find the underlying call.
  if (node->kind == ND_RETURN && node->lhs) {
    Node *call = node->lhs;
    while (call->kind == ND_CAST)
      call = call->lhs;

    if (call->kind == ND_FUNCALL &&
        call->lhs && call->lhs->kind == ND_VAR && call->lhs->var == current_fn) {
      // Simple self-recursion tail call
      call->tail_call = true;
    }
  }

  // Recurse
  mark_tail_calls(node->lhs, current_fn);
  mark_tail_calls(node->rhs, current_fn);
  mark_tail_calls(node->cond, current_fn);
  mark_tail_calls(node->then, current_fn);
  mark_tail_calls(node->els, current_fn);
  mark_tail_calls(node->init, current_fn);
  mark_tail_calls(node->inc, current_fn);
  for (Node *n = node->body; n; n = n->next) {
    mark_tail_calls(n, current_fn);
  }
}

static void tco_function(Obj *fn) {
  // Mark tail calls in this function
  mark_tail_calls(fn->body, fn);
}

// ========================================================================
// Main Optimization Driver
// ========================================================================

void optimize(Obj *prog) {
  // Constant folding pass
  for (Obj *fn = prog; fn; fn = fn->next) {
    if (fn->is_function && fn->is_definition && fn->body) {
      fn->body = fold_node(fn->body);
    }
  }

  // Dead code elimination
  for (Obj *fn = prog; fn; fn = fn->next) {
    if (fn->is_function && fn->is_definition && fn->body) {
      dce_block(&fn->body);
    }
  }

  // Tail call optimization
  for (Obj *fn = prog; fn; fn = fn->next) {
    if (fn->is_function && fn->is_definition && fn->body) {
      tco_function(fn);
    }
  }
}