#include "interpreter/eval/eval.hpp"
#include "interpreter/runtime/builtins.hpp"
#include <catherine/basic.hpp>
#include <cmath>
#include <stdexcept>

namespace cath::interp {

Interpreter::Interpreter(std::ostream& out, std::istream& in, std::ostream& err)
    : out_(out), in_(in), err_(err), globals_(std::make_shared<Environment>()) {}

static bool matchArgTypes(const std::vector<Param>& params, const std::vector<Value>& args, bool& exact) {
    if (params.size() != args.size()) {
        return false;
    }
    exact = true;
    for (size_t i = 0; i < params.size(); ++i) {
        TypeRef vt = valueType(args[i]);
        if (params[i].type.equals(vt)) {
            continue;
        }
        exact = false;
        if (params[i].type.kind == TypeRef::Kind::Float && vt.kind == TypeRef::Kind::Int) {
            continue;
        }
        return false;
    }
    return true;
}

const FuncDeclStmt* Interpreter::pickFuncOverload(
    const std::vector<const FuncDeclStmt*>& cands,
    const std::vector<Value>& args,
    const std::string& name,
    const SourceLoc& loc) const {
    const FuncDeclStmt* promo = nullptr;
    for (const auto* fn : cands) {
        bool exact = false;
        if (matchArgTypes(fn->params, args, exact)) {
            if (exact) return fn;
            promo = fn;
        }
    }
    if (promo) return promo;
    throw RuntimeError(loc, "no matching overload for function '" + name + "'");
}

const ClassCtor* Interpreter::pickCtorOverload(
    const std::vector<const ClassCtor*>& cands,
    const std::vector<Value>& args,
    const std::string& name,
    const SourceLoc& loc) const {
    const ClassCtor* promo = nullptr;
    for (const auto* ctor : cands) {
        bool exact = false;
        if (matchArgTypes(ctor->params, args, exact)) {
            if (exact) return ctor;
            promo = ctor;
        }
    }
    if (promo) return promo;
    throw RuntimeError(loc, "no matching constructor for class '" + name + "'");
}

const ClassMethod* Interpreter::pickMethodOverload(
    const std::vector<const ClassMethod*>& cands,
    const std::vector<Value>& args,
    const std::string& name,
    const SourceLoc& loc) const {
    const ClassMethod* promo = nullptr;
    for (const auto* m : cands) {
        bool exact = false;
        if (matchArgTypes(m->params, args, exact)) {
            if (exact) return m;
            promo = m;
        }
    }
    if (promo) return promo;
    throw RuntimeError(loc, "no matching overload for method '" + name + "'");
}

Value Interpreter::defaultValue(const TypeRef& type) {
    switch (type.kind) {
        case TypeRef::Kind::Int: return 0;
        case TypeRef::Kind::Float: return 0.0;
        case TypeRef::Kind::Bool: return false;
        case TypeRef::Kind::String: return std::string("");
        case TypeRef::Kind::List: {
            auto l = std::make_shared<ListVal>();
            l->elem_type = type.elem_type ? *type.elem_type : TypeRef::makeUnknown();
            return l;
        }
        case TypeRef::Kind::Any:
            return std::monostate{};
        case TypeRef::Kind::Class:
            return createObject(type.name, nullptr, SourceLoc{});
        default:
            return std::monostate{};
    }
}

std::shared_ptr<ObjectVal> Interpreter::createObject(
    const std::string& class_name,
    const std::vector<Value>* ctor_args,
    const SourceLoc& loc) {
    auto it = classes_.find(class_name);
    if (it == classes_.end()) {
        throw RuntimeError(loc, "unknown class '" + class_name + "'");
    }
    const ClassDeclStmt* cls = it->second;
    auto obj = std::make_shared<ObjectVal>();
    obj->class_name = class_name;

    for (const auto& f : cls->fields) {
        if (f.init_expr) {
            Value v = evalExpr(*f.init_expr, globals_, obj);
            if (f.type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(v)) {
                v = static_cast<double>(std::get<int>(v));
            }
            obj->fields[f.name] = std::move(v);
        } else {
            obj->fields[f.name] = defaultValue(f.type);
        }
    }

    if (ctor_args) {
        std::vector<const ClassCtor*> cands;
        for (const auto& c : cls->ctors) {
            cands.push_back(&c);
        }
        if (cands.empty()) {
            if (!ctor_args->empty()) {
                throw RuntimeError(loc, "class '" + class_name + "' has no constructor taking arguments");
            }
        } else {
            const ClassCtor* chosen = pickCtorOverload(cands, *ctor_args, class_name, loc);
            auto ctor_env = std::make_shared<Environment>(globals_);
            for (size_t i = 0; i < chosen->params.size(); ++i) {
                Value arg = (*ctor_args)[i];
                if (chosen->params[i].type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(arg)) {
                    arg = static_cast<double>(std::get<int>(arg));
                }
                ctor_env->define(chosen->params[i].name, chosen->params[i].type, std::move(arg));
            }
            try {
                execBlock(*chosen->body, ctor_env, obj, false);
            } catch (const ReturnSignal&) {
                // early return from constructor
            }
        }
    }

    return obj;
}

void Interpreter::registerDeclarations(const Program& program) {
    for (const auto& stmt : program.stmts) {
        if (auto* cls = dynamic_cast<const ClassDeclStmt*>(stmt.get())) {
            classes_[cls->name] = cls;
        } else if (auto* fn = dynamic_cast<const FuncDeclStmt*>(stmt.get())) {
            functions_[fn->name].push_back(fn);
        }
    }
}

int Interpreter::runProgram(const Program& program) {
    registerDeclarations(program);
    try {
        for (const auto& stmt : program.stmts) {
            if (dynamic_cast<const LibImportStmt*>(stmt.get()) ||
                dynamic_cast<const ClassDeclStmt*>(stmt.get()) ||
                dynamic_cast<const FuncDeclStmt*>(stmt.get())) {
                continue;
            }
            execStmt(*stmt, globals_, nullptr);
        }
    } catch (const EndSignal& sig) {
        return sig.code;
    }
    return 0;
}

std::optional<int> Interpreter::evalReplProgram(const Program& program) {
    retained_programs_.push_back(&program);
    registerDeclarations(program);
    try {
        for (const auto& stmt : program.stmts) {
            if (dynamic_cast<const LibImportStmt*>(stmt.get()) ||
                dynamic_cast<const ClassDeclStmt*>(stmt.get()) ||
                dynamic_cast<const FuncDeclStmt*>(stmt.get())) {
                continue;
            }
            execStmt(*stmt, globals_, nullptr);
        }
    } catch (const EndSignal& sig) {
        return sig.code;
    }
    return std::nullopt;
}

void Interpreter::execBlock(
    const BlockStmt& block,
    const std::shared_ptr<Environment>& env,
    const std::shared_ptr<ObjectVal>& self,
    bool push_scope) {
    auto target_env = push_scope ? std::make_shared<Environment>(env) : env;
    for (const auto& s : block.stmts) {
        execStmt(*s, target_env, self);
    }
}

void Interpreter::execStmt(
    const Stmt& stmt,
    const std::shared_ptr<Environment>& env,
    const std::shared_ptr<ObjectVal>& self) {
    if (auto* vd = dynamic_cast<const VarDeclStmt*>(&stmt)) {
        for (const auto& d : vd->decls) {
            Value val;
            if (d.has_ctor_args) {
                if (vd->type.kind == TypeRef::Kind::List) {
                    auto l = std::make_shared<ListVal>();
                    l->elem_type = vd->type.elem_type ? *vd->type.elem_type : TypeRef::makeAny();
                    for (const auto& a : d.ctor_args) {
                        Value el = evalExpr(*a, env, self);
                        if (l->elem_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(el)) {
                            el = static_cast<double>(std::get<int>(el));
                        }
                        l->items.push_back(std::move(el));
                    }
                    val = std::move(l);
                } else {
                    std::vector<Value> cargs;
                    for (const auto& a : d.ctor_args) {
                        cargs.push_back(evalExpr(*a, env, self));
                    }
                    val = createObject(vd->type.name, &cargs, d.loc);
                }
            } else if (d.init_expr) {
                val = evalExpr(*d.init_expr, env, self);
                if (vd->type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(val)) {
                    val = static_cast<double>(std::get<int>(val));
                }
            } else {
                val = defaultValue(vd->type);
            }
            env->define(d.name, vd->type, std::move(val));
        }
        return;
    }
    if (auto* ec = dynamic_cast<const EchoStmt*>(&stmt)) {
        Value v = evalExpr(*ec->expr, env, self);
        out_ << valueToString(v);
        if (ec->no_newline) {
            out_ << std::flush;
        } else {
            out_ << '\n';
        }
        return;
    }
    if (auto* in_stmt = dynamic_cast<const InputStmt*>(&stmt)) {
        if (in_stmt->prompt) {
            out_ << valueToString(evalExpr(*in_stmt->prompt, env, self)) << std::flush;
        }
        for (const auto& target : in_stmt->targets) {
            std::string line;
            std::getline(in_, line);
            Value parsed;
            try {
                switch (target->inferred_type.kind) {
                    case TypeRef::Kind::Int: parsed = catherine::basic::toInt(line); break;
                    case TypeRef::Kind::Float: parsed = catherine::basic::toFloat(line); break;
                    case TypeRef::Kind::Bool: parsed = catherine::basic::toBool(line); break;
                    case TypeRef::Kind::String:
                    case TypeRef::Kind::Any:
                    default:
                        parsed = line;
                        break;
                }
            } catch (const std::exception& e) {
                throw RuntimeError(target->loc, e.what());
            }

            if (auto* id = dynamic_cast<const IdentExpr*>(target.get())) {
                if (self && id->is_class_field) {
                    auto fit = self->fields.find(id->name);
                    if (fit != self->fields.end()) {
                        fit->second = std::move(parsed);
                        continue;
                    }
                }
                env->assign(id->name, std::move(parsed));
            } else if (auto* mem = dynamic_cast<const MemberExpr*>(target.get())) {
                auto obj = std::get<std::shared_ptr<ObjectVal>>(evalExpr(*mem->object, env, self));
                obj->fields[mem->member] = std::move(parsed);
            } else if (auto* idx = dynamic_cast<const IndexExpr*>(target.get())) {
                auto list = std::get<std::shared_ptr<ListVal>>(evalExpr(*idx->object, env, self));
                int i = std::get<int>(evalExpr(*idx->index, env, self));
                if (!list || i < 0 || i >= static_cast<int>(list->items.size())) {
                    throw RuntimeError(idx->loc, "list index out of bounds: " + std::to_string(i));
                }
                list->items[static_cast<size_t>(i)] = std::move(parsed);
            }
        }
        return;
    }
    if (auto* cl = dynamic_cast<const ClearStmt*>(&stmt)) {
        auto mk_default = [this](const TypeRef& t) { return defaultValue(t); };
        if (cl->clear_all) {
            env->clearCurrentScope(mk_default);
        } else {
            for (const auto& name : cl->targets) {
                try {
                    env->clearVar(name, mk_default);
                } catch (const std::exception& e) {
                    throw RuntimeError(cl->loc, e.what());
                }
            }
        }
        return;
    }
    if (dynamic_cast<const ClsStmt*>(&stmt)) {
        out_ << "\033[2J\033[H" << std::flush;
        return;
    }
    if (auto* end_stmt = dynamic_cast<const EndStmt*>(&stmt)) {
        int code = 0;
        if (end_stmt->code) {
            code = std::get<int>(evalExpr(*end_stmt->code, env, self));
        }
        throw EndSignal{code};
    }
    if (auto* ret = dynamic_cast<const ReturnStmt*>(&stmt)) {
        Value v = ret->value ? evalExpr(*ret->value, env, self) : std::monostate{};
        throw ReturnSignal{std::move(v)};
    }
    if (auto* blk = dynamic_cast<const BlockStmt*>(&stmt)) {
        execBlock(*blk, env, self, true);
        return;
    }
    if (auto* iff = dynamic_cast<const IfStmt*>(&stmt)) {
        if (std::get<bool>(evalExpr(*iff->cond, env, self))) {
            execBlock(*iff->then_branch, env, self, true);
        } else if (iff->else_branch) {
            execStmt(*iff->else_branch, env, self);
        }
        return;
    }
    if (dynamic_cast<const BreakStmt*>(&stmt)) {
        throw BreakSignal{};
    }
    if (dynamic_cast<const ContinueStmt*>(&stmt)) {
        throw ContinueSignal{};
    }
    if (auto* wh = dynamic_cast<const WhileStmt*>(&stmt)) {
        while (std::get<bool>(evalExpr(*wh->cond, env, self))) {
            try {
                execBlock(*wh->body, env, self, true);
            } catch (const BreakSignal&) {
                break;
            } catch (const ContinueSignal&) {
                continue;
            }
        }
        return;
    }
    if (auto* fr = dynamic_cast<const ForStmt*>(&stmt)) {
        auto loop_env = std::make_shared<Environment>(env);
        if (fr->init) {
            execStmt(*fr->init, loop_env, self);
        }
        while (!fr->cond || std::get<bool>(evalExpr(*fr->cond, loop_env, self))) {
            bool should_break = false;
            try {
                execBlock(*fr->body, loop_env, self, false);
            } catch (const BreakSignal&) {
                should_break = true;
            } catch (const ContinueSignal&) {
                // still run step expression below
            }
            if (should_break) {
                break;
            }
            if (fr->step) {
                evalExpr(*fr->step, loop_env, self);
            }
        }
        return;
    }
    if (auto* fe = dynamic_cast<const ForEachStmt*>(&stmt)) {
        Value iter_val = evalExpr(*fe->iterable, env, self);
        auto list = std::get<std::shared_ptr<ListVal>>(iter_val);
        if (!list) {
            return;
        }
        for (const auto& raw_item : list->items) {
            Value item = raw_item;
            if (fe->elem_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(item)) {
                item = static_cast<double>(std::get<int>(item));
            }
            auto iter_env = std::make_shared<Environment>(env);
            iter_env->define(fe->var_name, fe->elem_type, std::move(item));
            try {
                execBlock(*fe->body, iter_env, self, false);
            } catch (const BreakSignal&) {
                break;
            } catch (const ContinueSignal&) {
                continue;
            }
        }
        return;
    }
    if (auto* es = dynamic_cast<const ExprStmt*>(&stmt)) {
        evalExpr(*es->expr, env, self);
        return;
    }
}

Value Interpreter::invokeFunc(const FuncDeclStmt& fn, const std::vector<Value>& args) {
    auto fn_env = std::make_shared<Environment>(globals_);
    for (size_t i = 0; i < fn.params.size(); ++i) {
        Value arg = args[i];
        if (fn.params[i].type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(arg)) {
            arg = static_cast<double>(std::get<int>(arg));
        }
        fn_env->define(fn.params[i].name, fn.params[i].type, std::move(arg));
    }
    try {
        execBlock(*fn.body, fn_env, nullptr, false);
    } catch (const ReturnSignal& r) {
        Value v = r.value;
        if (fn.return_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(v)) {
            v = static_cast<double>(std::get<int>(v));
        }
        return v;
    }
    return std::monostate{};
}

Value Interpreter::invokeMethod(
    const ClassMethod& method,
    const std::shared_ptr<ObjectVal>& self,
    const std::vector<Value>& args) {
    auto m_env = std::make_shared<Environment>(globals_);
    for (size_t i = 0; i < method.params.size(); ++i) {
        Value arg = args[i];
        if (method.params[i].type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(arg)) {
            arg = static_cast<double>(std::get<int>(arg));
        }
        m_env->define(method.params[i].name, method.params[i].type, std::move(arg));
    }
    try {
        execBlock(*method.body, m_env, self, false);
    } catch (const ReturnSignal& r) {
        Value v = r.value;
        if (method.return_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(v)) {
            v = static_cast<double>(std::get<int>(v));
        }
        return v;
    }
    return std::monostate{};
}

Value Interpreter::evalExpr(
    const Expr& expr,
    const std::shared_ptr<Environment>& env,
    const std::shared_ptr<ObjectVal>& self) {
    if (auto* lit = dynamic_cast<const IntLitExpr*>(&expr)) return lit->value;
    if (auto* lit = dynamic_cast<const FloatLitExpr*>(&expr)) return lit->value;
    if (auto* lit = dynamic_cast<const BoolLitExpr*>(&expr)) return lit->value;
    if (auto* lit = dynamic_cast<const StringLitExpr*>(&expr)) return lit->value;

    if (auto* interp = dynamic_cast<const InterpStringExpr*>(&expr)) {
        std::string out;
        for (const auto& part : interp->parts) {
            if (!part.is_expr) {
                out += part.literal;
            } else {
                out += valueToString(evalExpr(*part.expr, env, self));
            }
        }
        return out;
    }

    if (auto* pipe = dynamic_cast<const CondPipeExpr*>(&expr)) {
        bool cond = std::get<bool>(evalExpr(*pipe->cond, env, self));
        return cond ? evalExpr(*pipe->true_expr, env, self) : evalExpr(*pipe->false_expr, env, self);
    }

    if (auto* tl = dynamic_cast<const TypeLitExpr*>(&expr)) {
        switch (tl->type.kind) {
            case TypeRef::Kind::Int: return std::string("int");
            case TypeRef::Kind::Float: return std::string("float");
            case TypeRef::Kind::Bool: return std::string("bool");
            case TypeRef::Kind::String: return std::string("string");
            case TypeRef::Kind::Void: return std::string("void");
            case TypeRef::Kind::Any: return std::string("any");
            case TypeRef::Kind::List: return std::string("list");
            case TypeRef::Kind::Class: return tl->type.name;
            default: return std::string("unknown");
        }
    }

    if (auto* list_lit = dynamic_cast<const ListLitExpr*>(&expr)) {
        auto l = std::make_shared<ListVal>();
        l->elem_type = list_lit->elem_type;
        for (const auto& el_expr : list_lit->elements) {
            Value el = evalExpr(*el_expr, env, self);
            if (l->elem_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(el)) {
                el = static_cast<double>(std::get<int>(el));
            }
            l->items.push_back(std::move(el));
        }
        return l;
    }

    if (auto* idx = dynamic_cast<const IndexExpr*>(&expr)) {
        Value obj_val = evalExpr(*idx->object, env, self);
        int i = std::get<int>(evalExpr(*idx->index, env, self));
        if (auto* s = std::get_if<std::string>(&obj_val)) {
            if (i < 0 || i >= static_cast<int>(s->size())) {
                throw RuntimeError(idx->loc, "string index out of bounds: " + std::to_string(i));
            }
            return std::string(1, (*s)[static_cast<size_t>(i)]);
        }
        auto list = std::get<std::shared_ptr<ListVal>>(obj_val);
        if (!list || i < 0 || i >= static_cast<int>(list->items.size())) {
            throw RuntimeError(idx->loc, "list index out of bounds: " + std::to_string(i));
        }
        return list->items[static_cast<size_t>(i)];
    }

    if (auto* up = dynamic_cast<const UpdateExpr*>(&expr)) {
        int delta = (up->op == "++") ? 1 : -1;
        auto bump = [&](const Value& cur) -> Value {
            if (auto* i = std::get_if<int>(&cur)) return *i + delta;
            if (auto* d = std::get_if<double>(&cur)) return *d + static_cast<double>(delta);
            throw RuntimeError(up->loc, "operator '" + up->op + "' requires numeric value");
        };
        if (auto* id = dynamic_cast<const IdentExpr*>(up->target.get())) {
            if (self && id->is_class_field) {
                auto fit = self->fields.find(id->name);
                if (fit != self->fields.end()) {
                    Value old_v = fit->second;
                    Value new_v = bump(old_v);
                    fit->second = new_v;
                    return up->is_prefix ? new_v : old_v;
                }
            }
            Binding* b = env->findBinding(id->name);
            if (!b) throw RuntimeError(up->loc, "undefined variable '" + id->name + "'");
            Value old_v = b->value;
            Value new_v = bump(old_v);
            b->value = new_v;
            return up->is_prefix ? new_v : old_v;
        }
        if (auto* mem = dynamic_cast<const MemberExpr*>(up->target.get())) {
            auto obj = std::get<std::shared_ptr<ObjectVal>>(evalExpr(*mem->object, env, self));
            Value old_v = obj->fields[mem->member];
            Value new_v = bump(old_v);
            obj->fields[mem->member] = new_v;
            return up->is_prefix ? new_v : old_v;
        }
        if (auto* idx = dynamic_cast<const IndexExpr*>(up->target.get())) {
            auto list = std::get<std::shared_ptr<ListVal>>(evalExpr(*idx->object, env, self));
            int i = std::get<int>(evalExpr(*idx->index, env, self));
            if (!list || i < 0 || i >= static_cast<int>(list->items.size())) {
                throw RuntimeError(up->loc, "list index out of bounds: " + std::to_string(i));
            }
            Value old_v = list->items[static_cast<size_t>(i)];
            Value new_v = bump(old_v);
            list->items[static_cast<size_t>(i)] = new_v;
            return up->is_prefix ? new_v : old_v;
        }
    }

    if (auto* id = dynamic_cast<const IdentExpr*>(&expr)) {
        if (id->is_type_literal) {
            return id->name;
        }
        if (!id->resolved_stdlib_module.empty()) {
            Value val;
            if (isStdlibConstant(id->resolved_stdlib_module, id->name, val)) {
                return val;
            }
        }
        if (env->exists(id->name) && !id->is_class_field) {
            return env->get(id->name);
        }
        if (self && id->is_class_field) {
            auto it = self->fields.find(id->name);
            if (it != self->fields.end()) {
                return it->second;
            }
        }
        // Fallback check if local parameter shadows a field
        if (env->exists(id->name)) {
            return env->get(id->name);
        }
        if (self) {
            auto it = self->fields.find(id->name);
            if (it != self->fields.end()) {
                return it->second;
            }
        }
        throw RuntimeError(id->loc, "undefined variable '" + id->name + "'");
    }

    if (auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
        Value v = evalExpr(*un->operand, env, self);
        if (un->op == "-") {
            if (auto* i = std::get_if<int>(&v)) return -(*i);
            return -std::get<double>(v);
        }
        if (un->op == "!") {
            return !std::get<bool>(v);
        }
    }

    if (auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
        if (bin->op == "&&") {
            bool l = std::get<bool>(evalExpr(*bin->left, env, self));
            return l && std::get<bool>(evalExpr(*bin->right, env, self));
        }
        if (bin->op == "||") {
            bool l = std::get<bool>(evalExpr(*bin->left, env, self));
            return l || std::get<bool>(evalExpr(*bin->right, env, self));
        }
        Value lv = evalExpr(*bin->left, env, self);
        Value rv = evalExpr(*bin->right, env, self);
        if (bin->op == "+") {
            if (std::holds_alternative<std::string>(lv) && std::holds_alternative<std::string>(rv)) {
                return std::get<std::string>(lv) + std::get<std::string>(rv);
            }
            if (std::holds_alternative<int>(lv) && std::holds_alternative<int>(rv)) {
                return std::get<int>(lv) + std::get<int>(rv);
            }
            return valueAsDouble(lv) + valueAsDouble(rv);
        }
        if (bin->op == "-") {
            if (std::holds_alternative<int>(lv) && std::holds_alternative<int>(rv)) {
                return std::get<int>(lv) - std::get<int>(rv);
            }
            return valueAsDouble(lv) - valueAsDouble(rv);
        }
        if (bin->op == "*") {
            if (std::holds_alternative<int>(lv) && std::holds_alternative<int>(rv)) {
                return std::get<int>(lv) * std::get<int>(rv);
            }
            return valueAsDouble(lv) * valueAsDouble(rv);
        }
        if (bin->op == "/") {
            if (std::holds_alternative<int>(lv) && std::holds_alternative<int>(rv)) {
                int r = std::get<int>(rv);
                if (r == 0) throw RuntimeError(bin->loc, "division by zero");
                return std::get<int>(lv) / r;
            }
            double r = valueAsDouble(rv);
            if (r == 0.0) throw RuntimeError(bin->loc, "division by zero");
            return valueAsDouble(lv) / r;
        }
        if (bin->op == "%") {
            int r = std::get<int>(rv);
            if (r == 0) throw RuntimeError(bin->loc, "modulo by zero");
            return std::get<int>(lv) % r;
        }
        if (bin->op == "==") return valueEquals(lv, rv);
        if (bin->op == "!=") return !valueEquals(lv, rv);
        if (bin->op == "<") return valueAsDouble(lv) < valueAsDouble(rv);
        if (bin->op == "<=") return valueAsDouble(lv) <= valueAsDouble(rv);
        if (bin->op == ">") return valueAsDouble(lv) > valueAsDouble(rv);
        if (bin->op == ">=") return valueAsDouble(lv) >= valueAsDouble(rv);
    }

    if (auto* as = dynamic_cast<const AssignExpr*>(&expr)) {
        Value rhs = evalExpr(*as->value, env, self);
        auto applyOp = [&](const Value& cur, const TypeRef& target_type) -> Value {
            if (as->op == "=") {
                if (target_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(rhs)) {
                    return static_cast<double>(std::get<int>(rhs));
                }
                return rhs;
            }
            if (as->op == "+=") {
                if (std::holds_alternative<std::string>(cur) && std::holds_alternative<std::string>(rhs)) {
                    return std::get<std::string>(cur) + std::get<std::string>(rhs);
                }
                if (target_type.kind == TypeRef::Kind::Int) {
                    return std::get<int>(cur) + std::get<int>(rhs);
                }
                return valueAsDouble(cur) + valueAsDouble(rhs);
            }
            if (as->op == "-=") {
                if (target_type.kind == TypeRef::Kind::Int) {
                    return std::get<int>(cur) - std::get<int>(rhs);
                }
                return valueAsDouble(cur) - valueAsDouble(rhs);
            }
            if (as->op == "*=") {
                if (target_type.kind == TypeRef::Kind::Int) {
                    return std::get<int>(cur) * std::get<int>(rhs);
                }
                return valueAsDouble(cur) * valueAsDouble(rhs);
            }
            if (as->op == "/=") {
                if (target_type.kind == TypeRef::Kind::Int) {
                    int r = std::get<int>(rhs);
                    if (r == 0) throw RuntimeError(as->loc, "division by zero");
                    return std::get<int>(cur) / r;
                }
                double r = valueAsDouble(rhs);
                if (r == 0.0) throw RuntimeError(as->loc, "division by zero");
                return valueAsDouble(cur) / r;
            }
            if (as->op == "%=") {
                int r = std::get<int>(rhs);
                if (r == 0) throw RuntimeError(as->loc, "modulo by zero");
                return std::get<int>(cur) % r;
            }
            throw RuntimeError(as->loc, "unknown assignment operator '" + as->op + "'");
        };

        if (auto* id = dynamic_cast<const IdentExpr*>(as->target.get())) {
            if (self && id->is_class_field) {
                auto fit = self->fields.find(id->name);
                if (fit != self->fields.end()) {
                    TypeRef ftype = TypeRef::makeUnknown();
                    const ClassDeclStmt* cls = classes_[self->class_name];
                    for (const auto& f : cls->fields) {
                        if (f.name == id->name) {
                            ftype = f.type;
                            break;
                        }
                    }
                    Value res = applyOp(fit->second, ftype);
                    fit->second = res;
                    return res;
                }
            }
            Binding* b = env->findBinding(id->name);
            if (!b) {
                throw RuntimeError(as->loc, "undefined variable '" + id->name + "'");
            }
            Value res = applyOp(b->value, b->type);
            b->value = res;
            return res;
        }
        if (auto* mem = dynamic_cast<const MemberExpr*>(as->target.get())) {
            Value obj_val = evalExpr(*mem->object, env, self);
            auto obj = std::get<std::shared_ptr<ObjectVal>>(obj_val);
            TypeRef ftype = TypeRef::makeUnknown();
            const ClassDeclStmt* cls = classes_[obj->class_name];
            for (const auto& f : cls->fields) {
                if (f.name == mem->member) {
                    ftype = f.type;
                    break;
                }
            }
            Value res = applyOp(obj->fields[mem->member], ftype);
            obj->fields[mem->member] = res;
            return res;
        }
        if (auto* idx = dynamic_cast<const IndexExpr*>(as->target.get())) {
            auto list = std::get<std::shared_ptr<ListVal>>(evalExpr(*idx->object, env, self));
            int i = std::get<int>(evalExpr(*idx->index, env, self));
            if (!list || i < 0 || i >= static_cast<int>(list->items.size())) {
                throw RuntimeError(as->loc, "list index out of bounds: " + std::to_string(i));
            }
            Value res = applyOp(list->items[static_cast<size_t>(i)], list->elem_type);
            list->items[static_cast<size_t>(i)] = res;
            return res;
        }
    }

    if (auto* call = dynamic_cast<const CallExpr*>(&expr)) {
        std::vector<Value> args;
        for (const auto& a : call->args) {
            args.push_back(evalExpr(*a, env, self));
        }
        if (!call->resolved_stdlib_module.empty()) {
            try {
                return callStdlibFunction(call->resolved_stdlib_module, call->callee_name, args, out_, in_, err_);
            } catch (const EndSignal&) {
                throw;
            } catch (const std::exception& e) {
                throw RuntimeError(call->loc, e.what());
            }
        }
        if (call->is_implicit_method && self) {
            const ClassDeclStmt* cls = classes_[self->class_name];
            std::vector<const ClassMethod*> cands;
            for (const auto& m : cls->methods) {
                if (m.name == call->callee_name) cands.push_back(&m);
            }
            const ClassMethod* chosen = pickMethodOverload(cands, args, call->callee_name, call->loc);
            return invokeMethod(*chosen, self, args);
        }
        auto fit = functions_.find(call->callee_name);
        if (fit == functions_.end()) {
            throw RuntimeError(call->loc, "undefined function '" + call->callee_name + "'");
        }
        const FuncDeclStmt* chosen = pickFuncOverload(fit->second, args, call->callee_name, call->loc);
        return invokeFunc(*chosen, args);
    }

    if (auto* mem = dynamic_cast<const MemberExpr*>(&expr)) {
        Value obj_val = evalExpr(*mem->object, env, self);
        auto obj = std::get<std::shared_ptr<ObjectVal>>(obj_val);
        auto it = obj->fields.find(mem->member);
        if (it == obj->fields.end()) {
            throw RuntimeError(mem->loc, "class '" + obj->class_name + "' has no field '" + mem->member + "'");
        }
        return it->second;
    }

    if (auto* mc = dynamic_cast<const MethodCallExpr*>(&expr)) {
        Value obj_val = evalExpr(*mc->object, env, self);
        std::vector<Value> args;
        for (const auto& a : mc->args) {
            args.push_back(evalExpr(*a, env, self));
        }
        if (mc->is_list_method) {
            try {
                return callListMethod(std::get<std::shared_ptr<ListVal>>(obj_val), mc->method, args);
            } catch (const std::exception& e) {
                throw RuntimeError(mc->loc, e.what());
            }
        }
        auto obj = std::get<std::shared_ptr<ObjectVal>>(obj_val);
        const ClassDeclStmt* cls = classes_[obj->class_name];
        std::vector<const ClassMethod*> cands;
        for (const auto& m : cls->methods) {
            if (m.name == mc->method) cands.push_back(&m);
        }
        const ClassMethod* chosen = pickMethodOverload(cands, args, mc->method, mc->loc);
        return invokeMethod(*chosen, obj, args);
    }

    throw RuntimeError(expr.loc, "unsupported expression node");
}

} // namespace cath::interp
