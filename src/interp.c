#include "obsidian.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int   g_returning = 0;
static Value g_retval;

static Value v_nil(void)        { Value v; v.type = V_NIL;   v.as.i = 0; return v; }
static Value v_bool(int b)      { Value v; v.type = V_BOOL;  v.as.b = b ? 1 : 0; return v; }
static Value v_int(long long i) { Value v; v.type = V_INT;   v.as.i = i; return v; }
static Value v_float(double f)  { Value v; v.type = V_FLOAT; v.as.f = f; return v; }
static Value v_str(char *s)     { Value v; v.type = V_STR;   v.as.s = s; return v; }

static Value v_arr(void) {
    Value v;
    v.type = V_ARR;
    v.as.arr.items = NULL;
    v.as.arr.n = 0;
    v.as.arr.cap = 0;
    return v;
}

static void arr_push(Value *a, Value item) {
    if (a->as.arr.n == a->as.arr.cap) {
        a->as.arr.cap = a->as.arr.cap ? a->as.arr.cap * 2 : 8;
        a->as.arr.items = (Value *)realloc(a->as.arr.items, sizeof(Value) * (size_t)a->as.arr.cap);
    }
    a->as.arr.items[a->as.arr.n++] = item;
}

static Value v_map(void) {
    Value v;
    v.type = V_MAP;
    v.as.map.keys = NULL;
    v.as.map.vals = NULL;
    v.as.map.n = 0;
    v.as.map.cap = 0;
    return v;
}

static Value *map_get(Value *m, const char *key) {
    for (int i = 0; i < m->as.map.n; i++)
        if (strcmp(m->as.map.keys[i], key) == 0) return &m->as.map.vals[i];
    return NULL;
}

static void map_put(Value *m, const char *key, Value val) {
    Value *slot = map_get(m, key);
    if (slot) { *slot = val; return; }
    if (m->as.map.n == m->as.map.cap) {
        m->as.map.cap = m->as.map.cap ? m->as.map.cap * 2 : 8;
        m->as.map.keys = (char **)realloc(m->as.map.keys, sizeof(char *) * (size_t)m->as.map.cap);
        m->as.map.vals = (Value *)realloc(m->as.map.vals, sizeof(Value) * (size_t)m->as.map.cap);
    }
    m->as.map.keys[m->as.map.n] = strdup(key);
    m->as.map.vals[m->as.map.n] = val;
    m->as.map.n++;
}

static int value_truthy(Value v) {
    switch (v.type) {
        case V_NIL:   return 0;
        case V_BOOL:  return v.as.b;
        case V_INT:   return v.as.i != 0;
        case V_FLOAT: return v.as.f != 0.0;
        case V_STR:   return v.as.s[0] != 0;
        case V_ARR:   return v.as.arr.n > 0;
        case V_MAP:   return v.as.map.n > 0;
        default:      return 1;
    }
}

static char *value_to_string(Value v) {
    char buf[64];
    switch (v.type) {
        case V_NIL:   return strdup("nil");
        case V_BOOL:  return strdup(v.as.b ? "true" : "false");
        case V_INT:   snprintf(buf, sizeof buf, "%lld", v.as.i); return strdup(buf);
        case V_FLOAT: snprintf(buf, sizeof buf, "%g", v.as.f);   return strdup(buf);
        case V_STR:   return strdup(v.as.s);
        case V_ARR: {
            size_t cap = 64, len = 0;
            char *out = (char *)malloc(cap);
            out[len++] = '[';
            for (int i = 0; i < v.as.arr.n; i++) {
                char *s = value_to_string(v.as.arr.items[i]);
                size_t sl = strlen(s);
                while (len + sl + 4 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
                if (i) out[len++] = ',';
                out[len++] = ' ';
                memcpy(out + len, s, sl);
                len += sl;
                free(s);
            }
            while (len + 3 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
            out[len++] = ' ';
            out[len++] = ']';
            out[len] = 0;
            return out;
        }
        case V_MAP: {
            size_t cap = 64, len = 0;
            char *out = (char *)malloc(cap);
            out[len++] = '{';
            for (int i = 0; i < v.as.map.n; i++) {
                char *s = value_to_string(v.as.map.vals[i]);
                size_t kl = strlen(v.as.map.keys[i]);
                size_t sl = strlen(s);
                while (len + kl + sl + 8 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
                if (i) out[len++] = ',';
                out[len++] = ' ';
                out[len++] = '"';
                memcpy(out + len, v.as.map.keys[i], kl);
                len += kl;
                out[len++] = '"';
                out[len++] = ':';
                out[len++] = ' ';
                memcpy(out + len, s, sl);
                len += sl;
                free(s);
            }
            while (len + 3 > cap) { cap *= 2; out = (char *)realloc(out, cap); }
            out[len++] = ' ';
            out[len++] = '}';
            out[len] = 0;
            return out;
        }
        default: return strdup("<fn>");
    }
}

static void print_value(Value v) {
    char *s = value_to_string(v);
    fputs(s, stdout);
    free(s);
}

static int values_equal(Value a, Value b) {
    if (a.type == V_INT && b.type == V_FLOAT) return (double)a.as.i == b.as.f;
    if (a.type == V_FLOAT && b.type == V_INT) return a.as.f == (double)b.as.i;
    if (a.type != b.type) return 0;
    switch (a.type) {
        case V_NIL:   return 1;
        case V_BOOL:  return a.as.b == b.as.b;
        case V_INT:   return a.as.i == b.as.i;
        case V_FLOAT: return a.as.f == b.as.f;
        case V_STR:   return strcmp(a.as.s, b.as.s) == 0;
        default:      return 1;
    }
}

static char *dupn_range(const char *s, size_t n) {
    char *d = (char *)malloc(n + 1);
    memcpy(d, s, n);
    d[n] = 0;
    return d;
}

static Env *env_new(Env *parent) {
    Env *e = (Env *)calloc(1, sizeof(Env));
    e->parent = parent;
    return e;
}

void env_set(Env *e, const char *name, Value v) {
    for (Env *cur = e; cur; cur = cur->parent) {
        for (int i = 0; i < cur->n; i++) {
            if (strcmp(cur->names[i], name) == 0) { cur->vals[i] = v; return; }
        }
    }
    if (e->n == e->cap) {
        e->cap = e->cap ? e->cap * 2 : 8;
        e->names = (char **)realloc(e->names, sizeof(char *) * (size_t)e->cap);
        e->vals  = (Value *)realloc(e->vals,  sizeof(Value) * (size_t)e->cap);
    }
    e->names[e->n] = strdup(name);
    e->vals[e->n] = v;
    e->n++;
}

void env_assign(Env *e, const char *name, Value v, int line) {
    for (Env *cur = e; cur; cur = cur->parent) {
        for (int i = 0; i < cur->n; i++) {
            if (strcmp(cur->names[i], name) == 0) { cur->vals[i] = v; return; }
        }
    }
    fprintf(stderr, "obsidian: linha %d: variavel '%s' nao definida\n", line, name);
    exit(1);
}

Value env_get(Env *e, const char *name, int line) {
    for (Env *cur = e; cur; cur = cur->parent) {
        for (int i = 0; i < cur->n; i++) {
            if (strcmp(cur->names[i], name) == 0) return cur->vals[i];
        }
    }
    fprintf(stderr, "obsidian: linha %d: variavel '%s' nao definida\n", line, name);
    exit(1);
    return v_nil();
}

static Value eval(Node *n, Env *env);

static Value call_value(Value f, Value *args, int nargs, int line) {
    if (f.type == V_BUILTIN) return f.as.bfn(args, nargs);
    if (f.type != V_FN) {
        fprintf(stderr, "obsidian: linha %d: valor nao chamavel\n", line);
        exit(1);
    }
    Node *decl = f.as.fn.decl;
    int nparams = decl->nkids - 1;
    if (nargs != nparams) {
        fprintf(stderr, "obsidian: linha %d: '%s' espera %d argumento(s), recebeu %d\n",
                line, decl->str ? decl->str : "<fn>", nparams, nargs);
        exit(1);
    }
    Env *scope = env_new(f.as.fn.env);
    for (int i = 0; i < nparams; i++)
        env_set(scope, decl->kids[i]->str, args[i]);
    Node *body = decl->kids[nparams];
    g_returning = 0;
    Value result = v_nil();
    for (int i = 0; i < body->nkids && !g_returning; i++)
        result = eval(body->kids[i], scope);
    if (g_returning) { result = g_retval; g_returning = 0; }
    return result;
}

static Value bi_print(Value *args, int nargs) {
    for (int i = 0; i < nargs; i++) print_value(args[i]);
    return v_nil();
}

static Value bi_len(Value *args, int nargs) {
    if (nargs != 1) { fprintf(stderr, "obsidian: len espera 1 argumento\n"); exit(1); }
    switch (args[0].type) {
        case V_STR: return v_int((long long)strlen(args[0].as.s));
        case V_ARR: return v_int(args[0].as.arr.n);
        case V_MAP: return v_int(args[0].as.map.n);
        default:
            fprintf(stderr, "obsidian: len nao suporta esse tipo\n");
            exit(1);
    }
    return v_nil();
}

static Value bi_push(Value *args, int nargs) {
    if (nargs != 2 || args[0].type != V_ARR) {
        fprintf(stderr, "obsidian: push espera (array, valor)\n");
        exit(1);
    }
    arr_push(&args[0], args[1]);
    return args[0];
}

static Value bi_pop(Value *args, int nargs) {
    if (nargs != 1 || args[0].type != V_ARR || args[0].as.arr.n == 0) {
        fprintf(stderr, "obsidian: pop espera array nao vazio\n");
        exit(1);
    }
    return args[0].as.arr.items[--args[0].as.arr.n];
}

static Value bi_map(Value *args, int nargs) {
    if (nargs != 2 || args[0].type != V_ARR) {
        fprintf(stderr, "obsidian: map espera (array, funcao)\n");
        exit(1);
    }
    Value out = v_arr();
    for (int i = 0; i < args[0].as.arr.n; i++) {
        Value one[1] = { args[0].as.arr.items[i] };
        arr_push(&out, call_value(args[1], one, 1, 0));
    }
    return out;
}

static Value bi_filter(Value *args, int nargs) {
    if (nargs != 2 || args[0].type != V_ARR) {
        fprintf(stderr, "obsidian: filter espera (array, funcao)\n");
        exit(1);
    }
    Value out = v_arr();
    for (int i = 0; i < args[0].as.arr.n; i++) {
        Value one[1] = { args[0].as.arr.items[i] };
        Value keep = call_value(args[1], one, 1, 0);
        if (value_truthy(keep)) arr_push(&out, args[0].as.arr.items[i]);
    }
    return out;
}

static Value bi_reduce(Value *args, int nargs) {
    if (nargs != 3 || args[0].type != V_ARR) {
        fprintf(stderr, "obsidian: reduce espera (array, funcao, inicial)\n");
        exit(1);
    }
    Value acc = args[2];
    for (int i = 0; i < args[0].as.arr.n; i++) {
        Value two[2] = { acc, args[0].as.arr.items[i] };
        acc = call_value(args[1], two, 2, 0);
    }
    return acc;
}

static Value bi_range(Value *args, int nargs) {
    long long a, b, step;
    if (nargs == 1) { a = 0; b = args[0].as.i; step = 1; }
    else if (nargs == 2) { a = args[0].as.i; b = args[1].as.i; step = 1; }
    else if (nargs == 3) { a = args[0].as.i; b = args[1].as.i; step = args[2].as.i; }
    else {
        fprintf(stderr, "obsidian: range espera 1 a 3 argumentos\n");
        exit(1);
    }
    if (step == 0) {
        fprintf(stderr, "obsidian: range com passo zero\n");
        exit(1);
    }
    Value out = v_arr();
    if (step > 0) for (long long i = a; i < b; i += step) arr_push(&out, v_int(i));
    else          for (long long i = a; i > b; i += step) arr_push(&out, v_int(i));
    return out;
}

static Value bi_keys(Value *args, int nargs) {
    if (nargs != 1 || args[0].type != V_MAP) {
        fprintf(stderr, "obsidian: keys espera um mapa\n");
        exit(1);
    }
    Value out = v_arr();
    for (int i = 0; i < args[0].as.map.n; i++)
        arr_push(&out, v_str(strdup(args[0].as.map.keys[i])));
    return out;
}

static Value bi_values(Value *args, int nargs) {
    if (nargs != 1 || args[0].type != V_MAP) {
        fprintf(stderr, "obsidian: values espera um mapa\n");
        exit(1);
    }
    Value out = v_arr();
    for (int i = 0; i < args[0].as.map.n; i++)
        arr_push(&out, args[0].as.map.vals[i]);
    return out;
}

static Value bi_type(Value *args, int nargs) {
    if (nargs != 1) { fprintf(stderr, "obsidian: type espera 1 argumento\n"); exit(1); }
    const char *s;
    switch (args[0].type) {
        case V_NIL:     s = "nil";   break;
        case V_BOOL:    s = "bool";  break;
        case V_INT:     s = "int";   break;
        case V_FLOAT:   s = "float"; break;
        case V_STR:     s = "str";   break;
        case V_ARR:     s = "array"; break;
        case V_MAP:     s = "map";   break;
        default:        s = "fn";    break;
    }
    return v_str(strdup(s));
}

static Value bi_str(Value *args, int nargs) {
    if (nargs != 1) { fprintf(stderr, "obsidian: str espera 1 argumento\n"); exit(1); }
    return v_str(value_to_string(args[0]));
}

static Value bi_num(Value *args, int nargs) {
    if (nargs != 1) { fprintf(stderr, "obsidian: num espera 1 argumento\n"); exit(1); }
    if (args[0].type == V_INT || args[0].type == V_FLOAT) return args[0];
    if (args[0].type != V_STR) {
        fprintf(stderr, "obsidian: num espera str ou numero\n");
        exit(1);
    }
    const char *s = args[0].as.s;
    char *end = NULL;
    if (strchr(s, '.')) return v_float(strtod(s, &end));
    return v_int(strtoll(s, &end, 10));
}

static Value bi_abs(Value *args, int nargs) {
    if (nargs != 1) { fprintf(stderr, "obsidian: abs espera 1 argumento\n"); exit(1); }
    if (args[0].type == V_INT)   return v_int(args[0].as.i < 0 ? -args[0].as.i : args[0].as.i);
    if (args[0].type == V_FLOAT) return v_float(args[0].as.f < 0 ? -args[0].as.f : args[0].as.f);
    fprintf(stderr, "obsidian: abs espera numero\n");
    exit(1);
    return v_nil();
}

static Value num_min_max(Value *args, int nargs, int is_max) {
    Value best;
    int n;
    Value *items;
    if (nargs == 1 && args[0].type == V_ARR) {
        n = args[0].as.arr.n;
        items = args[0].as.arr.items;
    } else {
        n = nargs;
        items = args;
    }
    if (n == 0) return v_nil();
    best = items[0];
    for (int i = 1; i < n; i++) {
        double a, b;
        if (best.type == V_INT) a = (double)best.as.i;
        else if (best.type == V_FLOAT) a = best.as.f;
        else { fprintf(stderr, "obsidian: min/max espera numeros\n"); exit(1); }
        if (items[i].type == V_INT) b = (double)items[i].as.i;
        else if (items[i].type == V_FLOAT) b = items[i].as.f;
        else { fprintf(stderr, "obsidian: min/max espera numeros\n"); exit(1); }
        if (is_max ? b > a : b < a) best = items[i];
    }
    return best;
}

static Value bi_min(Value *args, int nargs) { return num_min_max(args, nargs, 0); }
static Value bi_max(Value *args, int nargs) { return num_min_max(args, nargs, 1); }

static Value bi_sum(Value *args, int nargs) {
    if (nargs != 1 || args[0].type != V_ARR) {
        fprintf(stderr, "obsidian: sum espera um array\n");
        exit(1);
    }
    long long si = 0;
    double sf = 0.0;
    int isf = 0;
    for (int i = 0; i < args[0].as.arr.n; i++) {
        Value v = args[0].as.arr.items[i];
        if (v.type == V_INT) { si += v.as.i; sf += (double)v.as.i; }
        else if (v.type == V_FLOAT) { isf = 1; sf += v.as.f; }
        else { fprintf(stderr, "obsidian: sum espera numeros\n"); exit(1); }
    }
    return isf ? v_float(sf) : v_int(si);
}

static int g_sort_str = 0;

static int sort_cmp(const void *pa, const void *pb) {
    const Value *a = (const Value *)pa;
    const Value *b = (const Value *)pb;
    if (g_sort_str) return strcmp(a->as.s, b->as.s);
    double x = a->type == V_INT ? (double)a->as.i : a->as.f;
    double y = b->type == V_INT ? (double)b->as.i : b->as.f;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

static Value bi_sort(Value *args, int nargs) {
    if (nargs != 1 || args[0].type != V_ARR) {
        fprintf(stderr, "obsidian: sort espera um array\n");
        exit(1);
    }
    Value out = v_arr();
    for (int i = 0; i < args[0].as.arr.n; i++) arr_push(&out, args[0].as.arr.items[i]);
    if (out.as.arr.n > 1) {
        g_sort_str = out.as.arr.items[0].type == V_STR;
        qsort(out.as.arr.items, (size_t)out.as.arr.n, sizeof(Value), sort_cmp);
    }
    return out;
}

static Value bi_contains(Value *args, int nargs) {
    if (nargs != 2) { fprintf(stderr, "obsidian: contains espera 2 argumentos\n"); exit(1); }
    if (args[0].type == V_STR && args[1].type == V_STR)
        return v_bool(strstr(args[0].as.s, args[1].as.s) != NULL);
    if (args[0].type == V_ARR) {
        for (int i = 0; i < args[0].as.arr.n; i++)
            if (values_equal(args[0].as.arr.items[i], args[1])) return v_bool(1);
        return v_bool(0);
    }
    if (args[0].type == V_MAP && args[1].type == V_STR)
        return v_bool(map_get(&args[0], args[1].as.s) != NULL);
    fprintf(stderr, "obsidian: contains espera str, array ou mapa\n");
    exit(1);
    return v_nil();
}

static Value bi_split(Value *args, int nargs) {
    if (nargs != 2 || args[0].type != V_STR || args[1].type != V_STR) {
        fprintf(stderr, "obsidian: split espera (str, separador)\n");
        exit(1);
    }
    Value out = v_arr();
    const char *s = args[0].as.s;
    size_t sl = strlen(args[1].as.s);
    if (sl == 0) {
        arr_push(&out, v_str(strdup(s)));
        return out;
    }
    const char *cur = s;
    const char *hit;
    while ((hit = strstr(cur, args[1].as.s)) != NULL) {
        arr_push(&out, v_str(dupn_range(cur, (size_t)(hit - cur))));
        cur = hit + sl;
    }
    arr_push(&out, v_str(strdup(cur)));
    return out;
}

Env *global_env(void) {
    Env *g = env_new(NULL);
    static const struct { const char *name; BuiltinFn fn; } table[] = {
        { "print",    bi_print    },
        { "len",      bi_len      },
        { "push",     bi_push     },
        { "pop",      bi_pop      },
        { "map",      bi_map      },
        { "filter",   bi_filter   },
        { "reduce",   bi_reduce   },
        { "range",    bi_range    },
        { "keys",     bi_keys     },
        { "values",   bi_values   },
        { "type",     bi_type     },
        { "str",      bi_str      },
        { "num",      bi_num      },
        { "abs",      bi_abs      },
        { "min",      bi_min      },
        { "max",      bi_max      },
        { "sum",      bi_sum      },
        { "sort",     bi_sort     },
        { "contains", bi_contains },
        { "split",    bi_split    },
    };
    for (int i = 0; i < (int)(sizeof table / sizeof table[0]); i++) {
        Value v;
        v.type = V_BUILTIN;
        v.as.bfn = table[i].fn;
        env_set(g, table[i].name, v);
    }
    return g;
}

static Value eval(Node *n, Env *env) {
    switch (n->kind) {
        case ND_INT:   return v_int(n->inum);
        case ND_FLOAT: return v_float(n->fnum);
        case ND_STR:   return v_str(strdup(n->str));
        case ND_TRUE:  return v_bool(1);
        case ND_FALSE: return v_bool(0);
        case ND_NIL:   return v_nil();
        case ND_IDENT: return env_get(env, n->str, n->line);

        case ND_UNARY: {
            Value v = eval(n->kids[0], env);
            if (n->str[0] == '!') return v_bool(!value_truthy(v));
            if (v.type == V_INT)   return v_int(-v.as.i);
            if (v.type == V_FLOAT) return v_float(-v.as.f);
            fprintf(stderr, "obsidian: linha %d: operando invalido para '-'\n", n->line);
            exit(1);
        }

        case ND_AND: {
            Value l = eval(n->kids[0], env);
            if (!value_truthy(l)) return v_bool(0);
            return v_bool(value_truthy(eval(n->kids[1], env)));
        }
        case ND_OR: {
            Value l = eval(n->kids[0], env);
            if (value_truthy(l)) return v_bool(1);
            return v_bool(value_truthy(eval(n->kids[1], env)));
        }

        case ND_BINARY: {
            Value a = eval(n->kids[0], env);
            Value b = eval(n->kids[1], env);
            char op = n->str[0];
            int op2 = n->str[1];
            if (op == '=' && op2 == '=') return v_bool(values_equal(a, b));
            if (op == '!' && op2 == '=') return v_bool(!values_equal(a, b));
            if (op == '+' && op2 == 0 && a.type == V_STR && b.type == V_STR) {
                size_t la = strlen(a.as.s), lb = strlen(b.as.s);
                char *s = (char *)malloc(la + lb + 1);
                memcpy(s, a.as.s, la);
                memcpy(s + la, b.as.s, lb);
                s[la + lb] = 0;
                return v_str(s);
            }
            int both_int = a.type == V_INT && b.type == V_INT;
            double x, y;
            if (a.type == V_INT) x = (double)a.as.i;
            else if (a.type == V_FLOAT) x = a.as.f;
            else { fprintf(stderr, "obsidian: linha %d: operacao com tipo invalido\n", n->line); exit(1); }
            if (b.type == V_INT) y = (double)b.as.i;
            else if (b.type == V_FLOAT) y = b.as.f;
            else { fprintf(stderr, "obsidian: linha %d: operacao com tipo invalido\n", n->line); exit(1); }
            switch (op) {
                case '<': return v_bool(op2 == '=' ? x <= y : x < y);
                case '>': return v_bool(op2 == '=' ? x >= y : x > y);
                case '+': return both_int ? v_int(a.as.i + b.as.i) : v_float(x + y);
                case '-': return both_int ? v_int(a.as.i - b.as.i) : v_float(x - y);
                case '*': return both_int ? v_int(a.as.i * b.as.i) : v_float(x * y);
                case '/':
                    if (both_int) {
                        if (b.as.i == 0) { fprintf(stderr, "obsidian: linha %d: divisao por zero\n", n->line); exit(1); }
                        return v_int(a.as.i / b.as.i);
                    }
                    return v_float(x / y);
                case '%':
                    if (!both_int || b.as.i == 0) {
                        fprintf(stderr, "obsidian: linha %d: resto exige inteiros nao nulos\n", n->line);
                        exit(1);
                    }
                    return v_int(a.as.i % b.as.i);
            }
            fprintf(stderr, "obsidian: linha %d: operador desconhecido\n", n->line);
            exit(1);
        }

        case ND_CALL: {
            Value f = eval(n->kids[0], env);
            int nargs = n->nkids - 1;
            Value *args = nargs ? (Value *)malloc(sizeof(Value) * (size_t)nargs) : NULL;
            for (int i = 0; i < nargs; i++) args[i] = eval(n->kids[i + 1], env);
            Value r = call_value(f, args, nargs, n->line);
            free(args);
            return r;
        }

        case ND_INDEX: {
            Value obj = eval(n->kids[0], env);
            Value idx = eval(n->kids[1], env);
            if (obj.type == V_ARR) {
                if (idx.type != V_INT) { fprintf(stderr, "obsidian: linha %d: indice deve ser int\n", n->line); exit(1); }
                long long i = idx.as.i;
                if (i < 0) i += obj.as.arr.n;
                if (i < 0 || i >= obj.as.arr.n) {
                    fprintf(stderr, "obsidian: linha %d: indice fora do array\n", n->line);
                    exit(1);
                }
                return obj.as.arr.items[i];
            }
            if (obj.type == V_MAP) {
                if (idx.type != V_STR) { fprintf(stderr, "obsidian: linha %d: chave deve ser str\n", n->line); exit(1); }
                Value *v = map_get(&obj, idx.as.s);
                return v ? *v : v_nil();
            }
            fprintf(stderr, "obsidian: linha %d: tipo nao indexavel\n", n->line);
            exit(1);
        }

        case ND_MEMBER: {
            Value obj = eval(n->kids[0], env);
            if (obj.type != V_MAP) {
                fprintf(stderr, "obsidian: linha %d: '.' exige um mapa\n", n->line);
                exit(1);
            }
            Value *v = map_get(&obj, n->kids[1]->str);
            return v ? *v : v_nil();
        }

        case ND_LET: {
            Value v = eval(n->kids[0], env);
            env_set(env, n->str, v);
            return v_nil();
        }

        case ND_ASSIGN: {
            Node *target = n->kids[0];
            Value v = eval(n->kids[1], env);
            if (target->kind == ND_IDENT) {
                env_assign(env, target->str, v, n->line);
                return v;
            }
            if (target->kind == ND_INDEX) {
                Value obj = eval(target->kids[0], env);
                Value idx = eval(target->kids[1], env);
                if (obj.type == V_ARR) {
                    if (idx.type != V_INT) { fprintf(stderr, "obsidian: linha %d: indice deve ser int\n", n->line); exit(1); }
                    long long i = idx.as.i;
                    if (i < 0) i += obj.as.arr.n;
                    if (i < 0 || i >= obj.as.arr.n) {
                        fprintf(stderr, "obsidian: linha %d: indice fora do array\n", n->line);
                        exit(1);
                    }
                    obj.as.arr.items[i] = v;
                    return v;
                }
                if (obj.type == V_MAP) {
                    if (idx.type != V_STR) { fprintf(stderr, "obsidian: linha %d: chave deve ser str\n", n->line); exit(1); }
                    map_put(&obj, idx.as.s, v);
                    return v;
                }
                fprintf(stderr, "obsidian: linha %d: tipo nao indexavel\n", n->line);
                exit(1);
            }
            if (target->kind == ND_MEMBER) {
                Value obj = eval(target->kids[0], env);
                if (obj.type != V_MAP) {
                    fprintf(stderr, "obsidian: linha %d: '.' exige um mapa\n", n->line);
                    exit(1);
                }
                map_put(&obj, target->kids[1]->str, v);
                return v;
            }
            fprintf(stderr, "obsidian: linha %d: alvo de atribuicao invalido\n", n->line);
            exit(1);
        }

        case ND_BLOCK: {
            Env *scope = env_new(env);
            Value r = v_nil();
            for (int i = 0; i < n->nkids; i++) {
                r = eval(n->kids[i], scope);
                if (g_returning) break;
            }
            return r;
        }

        case ND_IF: {
            Value c = eval(n->kids[0], env);
            if (value_truthy(c)) return eval(n->kids[1], env);
            if (n->nkids > 2) return eval(n->kids[2], env);
            return v_nil();
        }

        case ND_WHILE: {
            while (value_truthy(eval(n->kids[0], env))) {
                eval(n->kids[1], env);
                if (g_returning) break;
            }
            return v_nil();
        }

        case ND_FOR: {
            Env *scope = env_new(env);
            eval(n->kids[0], scope);
            while (value_truthy(eval(n->kids[1], scope))) {
                eval(n->kids[3], scope);
                if (g_returning) break;
                eval(n->kids[2], scope);
            }
            return v_nil();
        }

        case ND_FN: {
            Value v;
            v.type = V_FN;
            v.as.fn.decl = n;
            v.as.fn.env = env;
            if (n->str) env_set(env, n->str, v);
            return v;
        }

        case ND_RETURN: {
            g_retval = n->nkids ? eval(n->kids[0], env) : v_nil();
            g_returning = 1;
            return g_retval;
        }

        case ND_ARRAY: {
            Value out = v_arr();
            for (int i = 0; i < n->nkids; i++)
                arr_push(&out, eval(n->kids[i], env));
            return out;
        }

        case ND_MAP: {
            Value out = v_map();
            for (int i = 0; i + 1 < n->nkids; i += 2) {
                Value k = eval(n->kids[i], env);
                map_put(&out, k.as.s, eval(n->kids[i + 1], env));
            }
            return out;
        }
    }
    return v_nil();
}

static int run_source(const char *src) {
    TokenList tl = lex_source(src);
    Node *prog = parse_tokens(&tl);
    Env *g = global_env();
    eval(prog, g);
    return 0;
}

int obsidian_run_string(const char *src) {
    return run_source(src);
}

int obsidian_run_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "obsidian: nao foi possivel abrir '%s'\n", path);
        return 1;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)size + 1);
    size_t got = fread(buf, 1, (size_t)size, f);
    buf[got] = 0;
    fclose(f);
    int rc = run_source(buf);
    free(buf);
    return rc;
}

int obsidian_repl(void) {
    char line[4096];
    char *buf = NULL;
    size_t cap = 0, len = 0;
    Env *g = global_env();
    printf("Obsidian 0.1.0-beta (C + Rust)\n");
    for (;;) {
        printf(len ? "... " : ">>> ");
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) break;
        size_t ll = strlen(line);
        if (len + ll + 1 > cap) {
            cap = (len + ll + 1) * 2;
            buf = (char *)realloc(buf, cap);
        }
        memcpy(buf + len, line, ll + 1);
        len += ll;
        int braces = 0;
        for (size_t i = 0; i < len; i++) {
            if (buf[i] == '{') braces++;
            else if (buf[i] == '}') braces--;
        }
        if (braces > 0) continue;
        if (len == 0) continue;
        if (buf[len - 1] == '\n') buf[len - 1] = 0;
        if (strcmp(buf, "sair") == 0 || strcmp(buf, "exit") == 0) break;
        TokenList tl = lex_source(buf);
        Node *prog = parse_tokens(&tl);
        Value r = eval(prog, g);
        if (r.type != V_NIL) {
            print_value(r);
            printf("\n");
        }
        len = 0;
    }
    return 0;
}
