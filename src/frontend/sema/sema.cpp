#include "frontend/sema/sema.hpp"
#include <algorithm>

namespace cath {

SemaContext::SemaContext() {
    scopes_.emplace_back(); // global scope
    imported_stdlibs_.insert("basic");
    registerBuiltinBasic();
}

void SemaContext::registerBuiltinBasic() {
    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params, std::string cpp_name = "") {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "basic", false, std::move(cpp_name)});
    };
    add("read", TypeRef::makeString(), {});
    add("read", TypeRef::makeString(), {TypeRef::makeString()});

    add("readInt", TypeRef::makeInt(), {});
    add("readInt", TypeRef::makeInt(), {TypeRef::makeString()});

    add("readFloat", TypeRef::makeFloat(), {});
    add("readFloat", TypeRef::makeFloat(), {TypeRef::makeString()});

    add("readBool", TypeRef::makeBool(), {});
    add("readBool", TypeRef::makeBool(), {TypeRef::makeString()});

    add("echoErr", TypeRef::makeVoid(), {TypeRef::makeString()});
    add("echoErr", TypeRef::makeVoid(), {TypeRef::makeInt()});
    add("echoErr", TypeRef::makeVoid(), {TypeRef::makeFloat()});
    add("echoErr", TypeRef::makeVoid(), {TypeRef::makeBool()});
    add("echoErr", TypeRef::makeVoid(), {TypeRef::makeAny()});

    add("assert", TypeRef::makeVoid(), {TypeRef::makeBool()}, "cath_assert");
    add("assert", TypeRef::makeVoid(), {TypeRef::makeBool(), TypeRef::makeString()}, "cath_assert");

    add("toInt", TypeRef::makeInt(), {TypeRef::makeString()});
    add("toInt", TypeRef::makeInt(), {TypeRef::makeFloat()});
    add("toInt", TypeRef::makeInt(), {TypeRef::makeAny()});

    add("toFloat", TypeRef::makeFloat(), {TypeRef::makeString()});
    add("toFloat", TypeRef::makeFloat(), {TypeRef::makeInt()});
    add("toFloat", TypeRef::makeFloat(), {TypeRef::makeAny()});

    add("toString", TypeRef::makeString(), {TypeRef::makeInt()});
    add("toString", TypeRef::makeString(), {TypeRef::makeFloat()});
    add("toString", TypeRef::makeString(), {TypeRef::makeBool()});
    add("toString", TypeRef::makeString(), {TypeRef::makeAny()});

    add("toBool", TypeRef::makeBool(), {TypeRef::makeString()});
    add("toBool", TypeRef::makeBool(), {TypeRef::makeAny()});
}

void SemaContext::registerBuiltinCleaning() {
    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params) {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "cleaning", false, ""});
    };
    add("cls", TypeRef::makeVoid(), {});
    add("end", TypeRef::makeVoid(), {});
    add("end", TypeRef::makeVoid(), {TypeRef::makeInt()});
}

void SemaContext::registerBuiltinMath() {
    stdlib_constants_["PI"] = {TypeRef::makeFloat(), "math"};
    stdlib_constants_["E"] = {TypeRef::makeFloat(), "math"};

    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params) {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "math", false, ""});
    };
    add("abs", TypeRef::makeInt(), {TypeRef::makeInt()});
    add("abs", TypeRef::makeFloat(), {TypeRef::makeFloat()});

    add("min", TypeRef::makeInt(), {TypeRef::makeInt(), TypeRef::makeInt()});
    add("min", TypeRef::makeFloat(), {TypeRef::makeFloat(), TypeRef::makeFloat()});

    add("max", TypeRef::makeInt(), {TypeRef::makeInt(), TypeRef::makeInt()});
    add("max", TypeRef::makeFloat(), {TypeRef::makeFloat(), TypeRef::makeFloat()});

    add("pow", TypeRef::makeFloat(), {TypeRef::makeFloat(), TypeRef::makeFloat()});
    add("sqrt", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("cbrt", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("hypot", TypeRef::makeFloat(), {TypeRef::makeFloat(), TypeRef::makeFloat()});

    add("floor", TypeRef::makeInt(), {TypeRef::makeFloat()});
    add("ceil", TypeRef::makeInt(), {TypeRef::makeFloat()});
    add("round", TypeRef::makeInt(), {TypeRef::makeFloat()});

    add("sin", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("cos", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("tan", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("asin", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("acos", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("atan", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("atan2", TypeRef::makeFloat(), {TypeRef::makeFloat(), TypeRef::makeFloat()});
    add("toRad", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("toDeg", TypeRef::makeFloat(), {TypeRef::makeFloat()});

    add("log", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("log10", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("log2", TypeRef::makeFloat(), {TypeRef::makeFloat()});
    add("exp", TypeRef::makeFloat(), {TypeRef::makeFloat()});

    add("clamp", TypeRef::makeInt(), {TypeRef::makeInt(), TypeRef::makeInt(), TypeRef::makeInt()});
    add("clamp", TypeRef::makeFloat(), {TypeRef::makeFloat(), TypeRef::makeFloat(), TypeRef::makeFloat()});
    add("sign", TypeRef::makeInt(), {TypeRef::makeInt()});
    add("sign", TypeRef::makeInt(), {TypeRef::makeFloat()});
    add("gcd", TypeRef::makeInt(), {TypeRef::makeInt(), TypeRef::makeInt()});
    add("lcm", TypeRef::makeInt(), {TypeRef::makeInt(), TypeRef::makeInt()});
}

void SemaContext::registerBuiltinText() {
    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params) {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "text", false, ""});
    };
    add("len", TypeRef::makeInt(), {TypeRef::makeString()});
    add("isEmpty", TypeRef::makeBool(), {TypeRef::makeString()});
    add("contains", TypeRef::makeBool(), {TypeRef::makeString(), TypeRef::makeString()});
    add("indexOf", TypeRef::makeInt(), {TypeRef::makeString(), TypeRef::makeString()});
    add("lastIndexOf", TypeRef::makeInt(), {TypeRef::makeString(), TypeRef::makeString()});
    add("startsWith", TypeRef::makeBool(), {TypeRef::makeString(), TypeRef::makeString()});
    add("endsWith", TypeRef::makeBool(), {TypeRef::makeString(), TypeRef::makeString()});
    add("charAt", TypeRef::makeString(), {TypeRef::makeString(), TypeRef::makeInt()});
    add("upper", TypeRef::makeString(), {TypeRef::makeString()});
    add("lower", TypeRef::makeString(), {TypeRef::makeString()});
    add("trimStart", TypeRef::makeString(), {TypeRef::makeString()});
    add("trimEnd", TypeRef::makeString(), {TypeRef::makeString()});
    add("trim", TypeRef::makeString(), {TypeRef::makeString()});
    add("replace", TypeRef::makeString(), {TypeRef::makeString(), TypeRef::makeString(), TypeRef::makeString()});
    add("sub", TypeRef::makeString(), {TypeRef::makeString(), TypeRef::makeInt(), TypeRef::makeInt()});
    add("reverse", TypeRef::makeString(), {TypeRef::makeString()});
    add("repeat", TypeRef::makeString(), {TypeRef::makeString(), TypeRef::makeInt()});
    add("isDigit", TypeRef::makeBool(), {TypeRef::makeString()});
    add("isAlpha", TypeRef::makeBool(), {TypeRef::makeString()});
    add("split", TypeRef::makeList(TypeRef::makeString()), {TypeRef::makeString(), TypeRef::makeString()});
    add("join", TypeRef::makeString(), {TypeRef::makeList(TypeRef::makeString()), TypeRef::makeString()});
}

void SemaContext::registerBuiltinFile() {
    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params) {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "file", false, ""});
    };
    add("readFile", TypeRef::makeString(), {TypeRef::makeString()});
    add("writeFile", TypeRef::makeVoid(), {TypeRef::makeString(), TypeRef::makeString()});
    add("appendFile", TypeRef::makeVoid(), {TypeRef::makeString(), TypeRef::makeString()});
    add("fileExists", TypeRef::makeBool(), {TypeRef::makeString()});
    add("deleteFile", TypeRef::makeBool(), {TypeRef::makeString()});
}

void SemaContext::registerBuiltinTime() {
    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params) {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "time", false, ""});
    };
    add("sleep", TypeRef::makeVoid(), {TypeRef::makeInt()});
    add("nowMs", TypeRef::makeInt(), {});
    add("nowSec", TypeRef::makeInt(), {});
}

void SemaContext::registerBuiltinRandom() {
    auto add = [&](const std::string& name, TypeRef ret, std::vector<TypeRef> params) {
        functions_[name].push_back(FuncSig{name, std::move(ret), std::move(params), "random", false, ""});
    };
    add("seed", TypeRef::makeVoid(), {TypeRef::makeInt()});
    add("randInt", TypeRef::makeInt(), {TypeRef::makeInt(), TypeRef::makeInt()});
    add("randFloat", TypeRef::makeFloat(), {});
}

void SemaContext::registerStdlib(const std::string& name, const SourceLoc& loc) {
    if (imported_stdlibs_.count(name)) {
        return; // idempotent
    }
    if (name == "basic") {
        imported_stdlibs_.insert(name);
        return;
    }
    if (name == "cleaning") {
        imported_stdlibs_.insert(name);
        registerBuiltinCleaning();
        return;
    }
    if (name == "math") {
        imported_stdlibs_.insert(name);
        registerBuiltinMath();
        return;
    }
    if (name == "text") {
        imported_stdlibs_.insert(name);
        registerBuiltinText();
        return;
    }
    if (name == "list") {
        imported_stdlibs_.insert(name);
        return;
    }
    if (name == "file") {
        imported_stdlibs_.insert(name);
        registerBuiltinFile();
        return;
    }
    if (name == "time") {
        imported_stdlibs_.insert(name);
        registerBuiltinTime();
        return;
    }
    if (name == "random") {
        imported_stdlibs_.insert(name);
        registerBuiltinRandom();
        return;
    }
    throw SemaError(loc, "unknown standard library '" + name + "'");
}

void SemaContext::pushScope() {
    scopes_.emplace_back();
}

void SemaContext::popScope() {
    if (scopes_.size() > 1) {
        scopes_.pop_back();
    }
}

void SemaContext::defineVar(const std::string& name, const TypeRef& type, const SourceLoc& loc) {
    auto& cur = scopes_.back();
    if (cur.count(name)) {
        throw SemaError(loc, "variable '" + name + "' is already declared in this scope");
    }
    cur[name] = type;
}

bool SemaContext::lookupVar(const std::string& name, TypeRef& out_type) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            out_type = found->second;
            return true;
        }
    }
    return false;
}

bool SemaContext::lookupVarInCurrentScope(const std::string& name) const {
    return scopes_.back().count(name) > 0;
}

void SemaContext::validateType(const TypeRef& type, const SourceLoc& loc, bool allow_void) const {
    if (type.kind == TypeRef::Kind::Void && !allow_void) {
        throw SemaError(loc, "type 'void' cannot be used here");
    }
    if (type.kind == TypeRef::Kind::List) {
        if (!hasStdlib("list")) {
            throw SemaError(loc, "type '" + type.toString() + "' requires 'lib list;'");
        }
        if (!type.elem_type) {
            throw SemaError(loc, "missing element type for 'list'");
        }
        validateType(*type.elem_type, loc, false);
        return;
    }
    if (type.kind == TypeRef::Kind::Any) {
        return;
    }
    if (type.kind == TypeRef::Kind::Class) {
        if (!classes_.count(type.name)) {
            throw SemaError(loc, "unknown type '" + type.name + "'");
        }
    }
}

bool SemaContext::isAssignable(const TypeRef& target, const TypeRef& value) const {
    if (target.equals(value)) {
        return true;
    }
    if (target.kind == TypeRef::Kind::Float && value.kind == TypeRef::Kind::Int) {
        return true;
    }
    if (target.kind == TypeRef::Kind::Any) {
        return value.kind == TypeRef::Kind::Int ||
               value.kind == TypeRef::Kind::Float ||
               value.kind == TypeRef::Kind::Bool ||
               value.kind == TypeRef::Kind::String ||
               value.kind == TypeRef::Kind::Any;
    }
    return false;
}

const FuncSig* SemaContext::resolveOverload(
    const std::vector<FuncSig>& candidates,
    const std::vector<TypeRef>& arg_types,
    const std::string& name,
    const SourceLoc& loc,
    bool check_access,
    const std::string& owner_class) const {
    std::vector<const FuncSig*> exact;
    std::vector<const FuncSig*> promoted;

    for (const auto& sig : candidates) {
        if (sig.param_types.size() != arg_types.size()) {
            continue;
        }
        bool is_exact = true;
        bool is_promo = true;
        for (size_t i = 0; i < arg_types.size(); ++i) {
            if (!sig.param_types[i].equals(arg_types[i])) {
                is_exact = false;
                if (!isAssignable(sig.param_types[i], arg_types[i])) {
                    is_promo = false;
                    break;
                }
            }
        }
        if (is_exact) {
            exact.push_back(&sig);
        } else if (is_promo) {
            promoted.push_back(&sig);
        }
    }

    const FuncSig* chosen = nullptr;
    if (exact.size() == 1) {
        chosen = exact[0];
    } else if (exact.size() > 1) {
        throw SemaError(loc, "ambiguous call to '" + name + "'");
    } else if (promoted.size() == 1) {
        chosen = promoted[0];
    } else if (promoted.size() > 1) {
        throw SemaError(loc, "ambiguous overloaded call to '" + name + "'");
    } else {
        std::string arg_str;
        for (size_t i = 0; i < arg_types.size(); ++i) {
            if (i > 0) arg_str += ", ";
            arg_str += arg_types[i].toString();
        }
        throw SemaError(loc, "no matching overload for '" + name + "(" + arg_str + ")'");
    }

    if (check_access && chosen->is_private && current_class_ != owner_class) {
        throw SemaError(loc, "cannot access private member '" + name + "' of class '" + owner_class + "'");
    }
    return chosen;
}

std::string SemaContext::stdlibHintForSymbol(const std::string& name) const {
    if (name == "PI" || name == "E" || name == "abs" || name == "min" ||
        name == "max" || name == "pow" || name == "sqrt" || name == "cbrt" ||
        name == "hypot" || name == "floor" || name == "ceil" || name == "round" ||
        name == "sin" || name == "cos" || name == "tan" || name == "asin" ||
        name == "acos" || name == "atan" || name == "atan2" || name == "toRad" ||
        name == "toDeg" || name == "log" || name == "log10" || name == "log2" ||
        name == "exp" || name == "clamp" || name == "sign" || name == "gcd" ||
        name == "lcm") {
        return " (hint: add 'lib math;')";
    }
    if (name == "len" || name == "isEmpty" || name == "contains" || name == "indexOf" ||
        name == "lastIndexOf" || name == "startsWith" || name == "endsWith" ||
        name == "charAt" || name == "upper" || name == "lower" || name == "trimStart" ||
        name == "trimEnd" || name == "trim" || name == "replace" || name == "sub" ||
        name == "reverse" || name == "repeat" || name == "isDigit" || name == "isAlpha" ||
        name == "split" || name == "join") {
        return " (hint: add 'lib text;')";
    }
    if (name == "cls" || name == "end" || name == "clear") {
        return " (hint: add 'lib cleaning;')";
    }
    if (name == "readFile" || name == "writeFile" || name == "appendFile" ||
        name == "fileExists" || name == "deleteFile") {
        return " (hint: add 'lib file;')";
    }
    if (name == "sleep" || name == "nowMs" || name == "nowSec") {
        return " (hint: add 'lib time;')";
    }
    if (name == "seed" || name == "randInt" || name == "randFloat") {
        return " (hint: add 'lib random;')";
    }
    return "";
}

void SemaContext::collectClassHeader(const ClassDeclStmt& cls) {
    if (classes_.count(cls.name)) {
        throw SemaError(cls.loc, "class '" + cls.name + "' is already declared");
    }
    ClassInfo info;
    info.name = cls.name;
    classes_[cls.name] = std::move(info);
}

void SemaContext::collectFuncHeader(const FuncDeclStmt& fn) {
    validateType(fn.return_type, fn.loc, true);
    std::vector<TypeRef> ptypes;
    for (const auto& p : fn.params) {
        validateType(p.type, p.loc, false);
        ptypes.push_back(p.type);
    }
    auto& overloads = functions_[fn.name];
    for (const auto& existing : overloads) {
        if (existing.param_types.size() == ptypes.size()) {
            bool same = true;
            for (size_t i = 0; i < ptypes.size(); ++i) {
                if (!existing.param_types[i].equals(ptypes[i])) {
                    same = false;
                    break;
                }
            }
            if (same) {
                throw SemaError(fn.loc, "duplicate function overload for '" + fn.name + "'");
            }
        }
    }
    overloads.push_back(FuncSig{fn.name, fn.return_type, std::move(ptypes), "", false, ""});
}

void SemaContext::checkProgram(Program& program) {
    // Pass 0: process lib imports & collect class names so types can forward-reference.
    for (auto& stmt : program.stmts) {
        if (auto* lib = dynamic_cast<LibImportStmt*>(stmt.get())) {
            if (!lib->is_user_lib) {
                registerStdlib(lib->name, lib->loc);
            }
        } else if (auto* cls = dynamic_cast<ClassDeclStmt*>(stmt.get())) {
            collectClassHeader(*cls);
        }
    }

    // Pass 1: collect class member signatures & free function signatures.
    for (auto& stmt : program.stmts) {
        if (auto* cls = dynamic_cast<ClassDeclStmt*>(stmt.get())) {
            auto& info = classes_[cls->name];
            for (const auto& f : cls->fields) {
                validateType(f.type, f.loc, false);
                if (info.fields.count(f.name)) {
                    throw SemaError(f.loc, "duplicate field '" + f.name + "' in class '" + cls->name + "'");
                }
                info.fields[f.name] = FieldInfo{f.type, f.is_private};
            }
            for (const auto& ctor : cls->ctors) {
                std::vector<TypeRef> ptypes;
                for (const auto& p : ctor.params) {
                    validateType(p.type, p.loc, false);
                    ptypes.push_back(p.type);
                }
                info.ctors.push_back(FuncSig{ctor.name, TypeRef::makeClass(cls->name), std::move(ptypes), "", ctor.is_private, ""});
            }
            for (const auto& m : cls->methods) {
                validateType(m.return_type, m.loc, true);
                std::vector<TypeRef> ptypes;
                for (const auto& p : m.params) {
                    validateType(p.type, p.loc, false);
                    ptypes.push_back(p.type);
                }
                info.methods[m.name].push_back(FuncSig{m.name, m.return_type, std::move(ptypes), "", m.is_private, ""});
            }
        } else if (auto* fn = dynamic_cast<FuncDeclStmt*>(stmt.get())) {
            collectFuncHeader(*fn);
        }
    }

    // Pass 2: check all statement bodies in source order.
    for (auto& stmt : program.stmts) {
        if (dynamic_cast<LibImportStmt*>(stmt.get())) {
            continue;
        }
        checkStmt(*stmt);
    }
}

void SemaContext::checkStmt(Stmt& stmt) {
    if (auto* cls = dynamic_cast<ClassDeclStmt*>(&stmt)) {
        checkClassDecl(*cls);
        return;
    }
    if (auto* fn = dynamic_cast<FuncDeclStmt*>(&stmt)) {
        checkFuncDecl(*fn);
        return;
    }
    if (auto* vd = dynamic_cast<VarDeclStmt*>(&stmt)) {
        checkVarDecl(*vd);
        return;
    }
    if (auto* ec = dynamic_cast<EchoStmt*>(&stmt)) {
        TypeRef t = checkExpr(*ec->expr);
        if (t.isVoid()) {
            throw SemaError(ec->loc, "cannot echo a void expression");
        }
        return;
    }
    if (auto* in_stmt = dynamic_cast<InputStmt*>(&stmt)) {
        if (in_stmt->prompt) {
            TypeRef pt = checkExpr(*in_stmt->prompt);
            if (pt.kind != TypeRef::Kind::String) {
                throw SemaError(in_stmt->prompt->loc, "input prompt must be a string, got " + pt.toString());
            }
        }
        for (auto& target : in_stmt->targets) {
            if (auto* idx = dynamic_cast<IndexExpr*>(target.get())) {
                TypeRef ot = checkExpr(*idx->object);
                if (ot.kind == TypeRef::Kind::String) {
                    throw SemaError(target->loc, "cannot input into string index (strings are immutable)");
                }
            }
            TypeRef tt = checkExpr(*target);
            if (tt.kind != TypeRef::Kind::Int &&
                tt.kind != TypeRef::Kind::Float &&
                tt.kind != TypeRef::Kind::Bool &&
                tt.kind != TypeRef::Kind::String &&
                tt.kind != TypeRef::Kind::Any) {
                throw SemaError(target->loc, "input does not support target type " + tt.toString());
            }
        }
        return;
    }
    if (auto* cl = dynamic_cast<ClearStmt*>(&stmt)) {
        if (!hasStdlib("cleaning")) {
            throw SemaError(cl->loc, "'clear' requires 'lib cleaning;'");
        }
        if (!cl->clear_all) {
            for (const auto& name : cl->targets) {
                TypeRef tmp;
                if (!lookupVar(name, tmp)) {
                    throw SemaError(cl->loc, "unknown variable '" + name + "' in clear statement");
                }
            }
        }
        return;
    }
    if (auto* cls_stmt = dynamic_cast<ClsStmt*>(&stmt)) {
        if (!hasStdlib("cleaning")) {
            throw SemaError(cls_stmt->loc, "'cls' requires 'lib cleaning;'");
        }
        return;
    }
    if (auto* end_stmt = dynamic_cast<EndStmt*>(&stmt)) {
        if (!hasStdlib("cleaning")) {
            throw SemaError(end_stmt->loc, "'end' requires 'lib cleaning;'");
        }
        if (end_stmt->code) {
            TypeRef t = checkExpr(*end_stmt->code);
            if (t.kind != TypeRef::Kind::Int) {
                throw SemaError(end_stmt->loc, "'end' exit code must be of type int, got " + t.toString());
            }
        }
        return;
    }
    if (auto* ret = dynamic_cast<ReturnStmt*>(&stmt)) {
        if (!in_function_) {
            throw SemaError(ret->loc, "'return' can only be used inside a function or method");
        }
        if (current_return_type_.isVoid()) {
            if (ret->value) {
                throw SemaError(ret->loc, "void function cannot return a value");
            }
        } else {
            if (!ret->value) {
                throw SemaError(ret->loc, "expected return value of type " + current_return_type_.toString());
            }
            TypeRef vt = checkExpr(*ret->value);
            if (!isAssignable(current_return_type_, vt)) {
                throw SemaError(ret->loc, "cannot return " + vt.toString() + " from function returning " + current_return_type_.toString());
            }
        }
        return;
    }
    if (auto* blk = dynamic_cast<BlockStmt*>(&stmt)) {
        checkBlock(*blk, true);
        return;
    }
    if (auto* iff = dynamic_cast<IfStmt*>(&stmt)) {
        TypeRef ct = checkExpr(*iff->cond);
        if (ct.kind != TypeRef::Kind::Bool) {
            throw SemaError(iff->loc, "if condition must be bool, got " + ct.toString());
        }
        checkBlock(*iff->then_branch, true);
        if (iff->else_branch) {
            checkStmt(*iff->else_branch);
        }
        return;
    }
    if (auto* brk = dynamic_cast<BreakStmt*>(&stmt)) {
        if (loop_depth_ == 0) {
            throw SemaError(brk->loc, "'break' can only be used inside a loop");
        }
        return;
    }
    if (auto* cont = dynamic_cast<ContinueStmt*>(&stmt)) {
        if (loop_depth_ == 0) {
            throw SemaError(cont->loc, "'continue' can only be used inside a loop");
        }
        return;
    }
    if (auto* wh = dynamic_cast<WhileStmt*>(&stmt)) {
        TypeRef ct = checkExpr(*wh->cond);
        if (ct.kind != TypeRef::Kind::Bool) {
            throw SemaError(wh->loc, "while condition must be bool, got " + ct.toString());
        }
        ++loop_depth_;
        checkBlock(*wh->body, true);
        --loop_depth_;
        return;
    }
    if (auto* fr = dynamic_cast<ForStmt*>(&stmt)) {
        pushScope();
        if (fr->init) {
            checkStmt(*fr->init);
        }
        if (fr->cond) {
            TypeRef ct = checkExpr(*fr->cond);
            if (ct.kind != TypeRef::Kind::Bool) {
                throw SemaError(fr->loc, "for condition must be bool, got " + ct.toString());
            }
        }
        if (fr->step) {
            checkExpr(*fr->step);
        }
        ++loop_depth_;
        checkBlock(*fr->body, false);
        --loop_depth_;
        popScope();
        return;
    }
    if (auto* fe = dynamic_cast<ForEachStmt*>(&stmt)) {
        validateType(fe->elem_type, fe->loc, false);
        TypeRef it_type = checkExpr(*fe->iterable);
        if (it_type.kind != TypeRef::Kind::List || !it_type.elem_type) {
            throw SemaError(fe->loc, "range-for requires a list iterable, got " + it_type.toString());
        }
        if (!isAssignable(fe->elem_type, *it_type.elem_type)) {
            throw SemaError(fe->loc, "cannot iterate list<" + it_type.elem_type->toString() + "> as " + fe->elem_type.toString());
        }
        pushScope();
        defineVar(fe->var_name, fe->elem_type, fe->var_loc);
        ++loop_depth_;
        checkBlock(*fe->body, false);
        --loop_depth_;
        popScope();
        return;
    }
    if (auto* es = dynamic_cast<ExprStmt*>(&stmt)) {
        checkExpr(*es->expr);
        return;
    }
}

void SemaContext::checkClassDecl(ClassDeclStmt& cls) {
    std::string prev_class = current_class_;
    current_class_ = cls.name;

    for (auto& f : cls.fields) {
        if (f.init_expr) {
            TypeRef vt = checkExpr(*f.init_expr);
            if (!isAssignable(f.type, vt)) {
                throw SemaError(f.loc, "cannot initialize field '" + f.name + "' of type " + f.type.toString() + " with " + vt.toString());
            }
        }
    }

    auto& info = classes_[cls.name];

    for (auto& ctor : cls.ctors) {
        pushScope();
        for (const auto& [fname, finfo] : info.fields) {
            scopes_.back()[fname] = finfo.type;
        }
        for (const auto& p : ctor.params) {
            scopes_.back()[p.name] = p.type;
        }
        bool prev_in_fn = in_function_;
        TypeRef prev_ret = current_return_type_;
        in_function_ = true;
        current_return_type_ = TypeRef::makeVoid();
        checkBlock(*ctor.body, false);
        in_function_ = prev_in_fn;
        current_return_type_ = prev_ret;
        popScope();
    }

    for (auto& m : cls.methods) {
        pushScope();
        for (const auto& [fname, finfo] : info.fields) {
            scopes_.back()[fname] = finfo.type;
        }
        for (const auto& p : m.params) {
            scopes_.back()[p.name] = p.type;
        }
        bool prev_in_fn = in_function_;
        TypeRef prev_ret = current_return_type_;
        in_function_ = true;
        current_return_type_ = m.return_type;
        checkBlock(*m.body, false);
        in_function_ = prev_in_fn;
        current_return_type_ = prev_ret;
        popScope();
    }

    current_class_ = prev_class;
}

void SemaContext::checkFuncDecl(FuncDeclStmt& fn) {
    pushScope();
    for (const auto& p : fn.params) {
        defineVar(p.name, p.type, p.loc);
    }
    bool prev_in_fn = in_function_;
    TypeRef prev_ret = current_return_type_;
    in_function_ = true;
    current_return_type_ = fn.return_type;
    checkBlock(*fn.body, false);
    in_function_ = prev_in_fn;
    current_return_type_ = prev_ret;
    popScope();
}

void SemaContext::checkBlock(BlockStmt& block, bool push_new_scope) {
    if (push_new_scope) {
        pushScope();
    }
    for (auto& s : block.stmts) {
        checkStmt(*s);
    }
    if (push_new_scope) {
        popScope();
    }
}

void SemaContext::checkVarDecl(VarDeclStmt& decl) {
    validateType(decl.type, decl.loc, false);
    for (auto& d : decl.decls) {
        if (d.has_ctor_args) {
            if (decl.type.kind == TypeRef::Kind::List) {
                const TypeRef& elem = *decl.type.elem_type;
                for (auto& arg : d.ctor_args) {
                    TypeRef at = checkExpr(*arg);
                    if (!isAssignable(elem, at)) {
                        throw SemaError(arg->loc, "cannot initialize list<" + elem.toString() + "> element with " + at.toString());
                    }
                }
            } else if (decl.type.kind == TypeRef::Kind::Class) {
                const auto& info = classes_[decl.type.name];
                std::vector<TypeRef> arg_types;
                for (auto& arg : d.ctor_args) {
                    arg_types.push_back(checkExpr(*arg));
                }
                if (info.ctors.empty()) {
                    if (!arg_types.empty()) {
                        throw SemaError(d.loc, "class '" + decl.type.name + "' has no constructor taking arguments");
                    }
                } else {
                    resolveOverload(info.ctors, arg_types, decl.type.name, d.loc, true, decl.type.name);
                }
            } else {
                throw SemaError(d.loc, "bracket constructor syntax '[...]' can only be used with class or list types");
            }
        } else if (d.init_expr) {
            if (auto* lit = dynamic_cast<ListLitExpr*>(d.init_expr.get()); lit && decl.type.kind == TypeRef::Kind::List) {
                lit->elem_type = *decl.type.elem_type;
                for (auto& el : lit->elements) {
                    TypeRef et = checkExpr(*el);
                    if (!isAssignable(lit->elem_type, et)) {
                        throw SemaError(el->loc, "cannot initialize list<" + lit->elem_type.toString() + "> element with " + et.toString());
                    }
                }
                lit->inferred_type = decl.type;
            } else {
                TypeRef vt = checkExpr(*d.init_expr);
                if (!isAssignable(decl.type, vt)) {
                    throw SemaError(d.loc, "cannot initialize variable '" + d.name + "' of type " + decl.type.toString() + " with " + vt.toString());
                }
            }
        }
        defineVar(d.name, decl.type, d.loc);
    }
}

TypeRef SemaContext::checkExpr(Expr& expr) {
    if (dynamic_cast<IntLitExpr*>(&expr)) {
        expr.inferred_type = TypeRef::makeInt();
        return expr.inferred_type;
    }
    if (dynamic_cast<FloatLitExpr*>(&expr)) {
        expr.inferred_type = TypeRef::makeFloat();
        return expr.inferred_type;
    }
    if (dynamic_cast<BoolLitExpr*>(&expr)) {
        expr.inferred_type = TypeRef::makeBool();
        return expr.inferred_type;
    }
    if (dynamic_cast<StringLitExpr*>(&expr)) {
        expr.inferred_type = TypeRef::makeString();
        return expr.inferred_type;
    }
    if (auto* interp = dynamic_cast<InterpStringExpr*>(&expr)) {
        for (auto& part : interp->parts) {
            if (part.is_expr) {
                TypeRef pt = checkExpr(*part.expr);
                if (pt.isVoid()) {
                    throw SemaError(part.expr->loc, "cannot interpolate a void expression");
                }
            }
        }
        expr.inferred_type = TypeRef::makeString();
        return expr.inferred_type;
    }
    if (auto* pipe = dynamic_cast<CondPipeExpr*>(&expr)) {
        TypeRef ct = checkExpr(*pipe->cond);
        if (ct.kind != TypeRef::Kind::Bool) {
            throw SemaError(pipe->loc, "conditional interpolation condition must be bool, got " + ct.toString());
        }
        TypeRef tt = checkExpr(*pipe->true_expr);
        TypeRef ft = checkExpr(*pipe->false_expr);
        if (tt.isVoid() || ft.isVoid()) {
            throw SemaError(pipe->loc, "conditional interpolation branches cannot be void");
        }
        if (tt.equals(ft)) {
            expr.inferred_type = tt;
        } else if (tt.isNumeric() && ft.isNumeric()) {
            expr.inferred_type = TypeRef::makeFloat();
        } else {
            expr.inferred_type = TypeRef::makeString();
        }
        return expr.inferred_type;
    }
    if (auto* tl = dynamic_cast<TypeLitExpr*>(&expr)) {
        validateType(tl->type, tl->loc, true);
        expr.inferred_type = TypeRef::makeString();
        return expr.inferred_type;
    }
    if (auto* list_lit = dynamic_cast<ListLitExpr*>(&expr)) {
        if (!hasStdlib("list")) {
            throw SemaError(list_lit->loc, "list literal requires 'lib list;'");
        }
        TypeRef inferred = TypeRef::makeUnknown();
        for (auto& el : list_lit->elements) {
            TypeRef et = checkExpr(*el);
            if (et.isVoid()) {
                throw SemaError(el->loc, "list element cannot be void");
            }
            if (inferred.isUnknown()) {
                inferred = et;
            } else if (!inferred.equals(et)) {
                if (inferred.isNumeric() && et.isNumeric()) {
                    inferred = TypeRef::makeFloat();
                } else {
                    inferred = TypeRef::makeAny();
                }
            }
        }
        if (inferred.isUnknown()) {
            inferred = TypeRef::makeAny();
        }
        list_lit->elem_type = inferred;
        expr.inferred_type = TypeRef::makeList(inferred);
        return expr.inferred_type;
    }
    if (auto* idx = dynamic_cast<IndexExpr*>(&expr)) {
        TypeRef ot = checkExpr(*idx->object);
        TypeRef it = checkExpr(*idx->index);
        if (it.kind != TypeRef::Kind::Int) {
            throw SemaError(idx->loc, "index expression must be int, got " + it.toString());
        }
        if (ot.kind == TypeRef::Kind::List && ot.elem_type) {
            expr.inferred_type = *ot.elem_type;
            return expr.inferred_type;
        }
        if (ot.kind == TypeRef::Kind::String) {
            expr.inferred_type = TypeRef::makeString();
            return expr.inferred_type;
        }
        throw SemaError(idx->loc, "cannot index into type " + ot.toString());
    }
    if (auto* up = dynamic_cast<UpdateExpr*>(&expr)) {
        if (auto* idx = dynamic_cast<IndexExpr*>(up->target.get())) {
            TypeRef ot = checkExpr(*idx->object);
            if (ot.kind == TypeRef::Kind::String) {
                throw SemaError(up->loc, "cannot apply '" + up->op + "' to immutable string character");
            }
        }
        TypeRef tt = checkExpr(*up->target);
        if (!tt.isNumeric()) {
            throw SemaError(up->loc, "operator '" + up->op + "' requires numeric operand, got " + tt.toString());
        }
        expr.inferred_type = tt;
        return tt;
    }
    if (auto* id = dynamic_cast<IdentExpr*>(&expr)) {
        if (id->is_type_literal) {
            expr.inferred_type = TypeRef::makeString();
            return expr.inferred_type;
        }
        TypeRef t;
        if (lookupVar(id->name, t)) {
            if (!current_class_.empty() && classes_[current_class_].fields.count(id->name)) {
                id->is_class_field = true;
            }
            expr.inferred_type = t;
            return t;
        }
        auto cit = stdlib_constants_.find(id->name);
        if (cit != stdlib_constants_.end()) {
            id->resolved_stdlib_module = cit->second.second;
            expr.inferred_type = cit->second.first;
            return expr.inferred_type;
        }
        throw SemaError(id->loc, "unknown variable '" + id->name + "'" + stdlibHintForSymbol(id->name));
    }
    if (auto* un = dynamic_cast<UnaryExpr*>(&expr)) {
        TypeRef ot = checkExpr(*un->operand);
        if (un->op == "-") {
            if (!ot.isNumeric()) {
                throw SemaError(un->loc, "unary '-' requires numeric operand, got " + ot.toString());
            }
            expr.inferred_type = ot;
            return ot;
        }
        if (un->op == "!") {
            if (ot.kind != TypeRef::Kind::Bool) {
                throw SemaError(un->loc, "unary '!' requires bool operand, got " + ot.toString());
            }
            expr.inferred_type = TypeRef::makeBool();
            return expr.inferred_type;
        }
        throw SemaError(un->loc, "unknown unary operator '" + un->op + "'");
    }
    if (auto* bin = dynamic_cast<BinaryExpr*>(&expr)) {
        if (bin->op == "==" || bin->op == "!=") {
            // Allow `check(x) == ClassName` / `ClassName == check(x)` type literals.
            auto isCheckCall = [](const Expr* e) {
                auto* c = dynamic_cast<const CallExpr*>(e);
                return c && c->callee_name == "check" && c->args.size() == 1;
            };
            auto tryMarkClassTypeLit = [&](Expr* e) {
                auto* id = dynamic_cast<IdentExpr*>(e);
                if (!id) return;
                TypeRef tmp;
                if (!lookupVar(id->name, tmp) && classes_.count(id->name)) {
                    id->is_type_literal = true;
                    id->inferred_type = TypeRef::makeString();
                }
            };
            if (isCheckCall(bin->left.get())) {
                tryMarkClassTypeLit(bin->right.get());
            } else if (isCheckCall(bin->right.get())) {
                tryMarkClassTypeLit(bin->left.get());
            }
        }
        TypeRef lt = checkExpr(*bin->left);
        TypeRef rt = checkExpr(*bin->right);
        if (bin->op == "+") {
            if (lt.kind == TypeRef::Kind::String && rt.kind == TypeRef::Kind::String) {
                expr.inferred_type = TypeRef::makeString();
                return expr.inferred_type;
            }
            if (lt.isNumeric() && rt.isNumeric()) {
                expr.inferred_type = (lt.kind == TypeRef::Kind::Float || rt.kind == TypeRef::Kind::Float)
                    ? TypeRef::makeFloat() : TypeRef::makeInt();
                return expr.inferred_type;
            }
            throw SemaError(bin->loc, "operator '+' cannot be applied to " + lt.toString() + " and " + rt.toString());
        }
        if (bin->op == "-" || bin->op == "*" || bin->op == "/") {
            if (!lt.isNumeric() || !rt.isNumeric()) {
                throw SemaError(bin->loc, "operator '" + bin->op + "' requires numeric operands, got " + lt.toString() + " and " + rt.toString());
            }
            expr.inferred_type = (lt.kind == TypeRef::Kind::Float || rt.kind == TypeRef::Kind::Float)
                ? TypeRef::makeFloat() : TypeRef::makeInt();
            return expr.inferred_type;
        }
        if (bin->op == "%") {
            if (lt.kind != TypeRef::Kind::Int || rt.kind != TypeRef::Kind::Int) {
                throw SemaError(bin->loc, "operator '%' requires int operands, got " + lt.toString() + " and " + rt.toString());
            }
            expr.inferred_type = TypeRef::makeInt();
            return expr.inferred_type;
        }
        if (bin->op == "<" || bin->op == "<=" || bin->op == ">" || bin->op == ">=") {
            if (!lt.isNumeric() || !rt.isNumeric()) {
                throw SemaError(bin->loc, "comparison operator '" + bin->op + "' requires numeric operands");
            }
            expr.inferred_type = TypeRef::makeBool();
            return expr.inferred_type;
        }
        if (bin->op == "==" || bin->op == "!=") {
            if (!lt.equals(rt) && !(lt.isNumeric() && rt.isNumeric())) {
                throw SemaError(bin->loc, "cannot compare " + lt.toString() + " with " + rt.toString());
            }
            expr.inferred_type = TypeRef::makeBool();
            return expr.inferred_type;
        }
        if (bin->op == "&&" || bin->op == "||") {
            if (lt.kind != TypeRef::Kind::Bool || rt.kind != TypeRef::Kind::Bool) {
                throw SemaError(bin->loc, "logical operator '" + bin->op + "' requires bool operands");
            }
            expr.inferred_type = TypeRef::makeBool();
            return expr.inferred_type;
        }
        throw SemaError(bin->loc, "unknown binary operator '" + bin->op + "'");
    }
    if (auto* as = dynamic_cast<AssignExpr*>(&expr)) {
        if (auto* idx = dynamic_cast<IndexExpr*>(as->target.get())) {
            TypeRef ot = checkExpr(*idx->object);
            if (ot.kind == TypeRef::Kind::String) {
                throw SemaError(as->loc, "cannot assign to string index (strings are immutable)");
            }
        }
        TypeRef tt = checkExpr(*as->target);
        TypeRef vt = checkExpr(*as->value);
        if (as->op == "=") {
            if (!isAssignable(tt, vt)) {
                throw SemaError(as->loc, "cannot assign " + vt.toString() + " to " + tt.toString());
            }
        } else if (as->op == "+=") {
            bool ok_str = (tt.kind == TypeRef::Kind::String && vt.kind == TypeRef::Kind::String);
            bool ok_num = (tt.isNumeric() && vt.isNumeric() && isAssignable(tt, vt));
            if (!ok_str && !ok_num) {
                throw SemaError(as->loc, "operator '+=' cannot be applied to " + tt.toString() + " and " + vt.toString());
            }
        } else if (as->op == "-=" || as->op == "*=" || as->op == "/=") {
            if (!(tt.isNumeric() && vt.isNumeric() && isAssignable(tt, vt))) {
                throw SemaError(as->loc, "operator '" + as->op + "' cannot be applied to " + tt.toString() + " and " + vt.toString());
            }
        } else if (as->op == "%=") {
            if (tt.kind != TypeRef::Kind::Int || vt.kind != TypeRef::Kind::Int) {
                throw SemaError(as->loc, "operator '%=' requires int operands, got " + tt.toString() + " and " + vt.toString());
            }
        } else {
            throw SemaError(as->loc, "unknown assignment operator '" + as->op + "'");
        }
        expr.inferred_type = tt;
        return tt;
    }
    if (auto* call = dynamic_cast<CallExpr*>(&expr)) {
        return checkCall(*call);
    }
    if (auto* mem = dynamic_cast<MemberExpr*>(&expr)) {
        TypeRef ot = checkExpr(*mem->object);
        if (ot.kind != TypeRef::Kind::Class) {
            throw SemaError(mem->loc, "cannot access member '" + mem->member + "' on non-class type " + ot.toString());
        }
        const auto& info = classes_[ot.name];
        auto fit = info.fields.find(mem->member);
        if (fit == info.fields.end()) {
            throw SemaError(mem->loc, "class '" + ot.name + "' has no field '" + mem->member + "'");
        }
        if (fit->second.is_private && current_class_ != ot.name) {
            throw SemaError(mem->loc, "cannot access private field '" + mem->member + "' of class '" + ot.name + "'");
        }
        expr.inferred_type = fit->second.type;
        return expr.inferred_type;
    }
    if (auto* mc = dynamic_cast<MethodCallExpr*>(&expr)) {
        return checkMethodCall(*mc);
    }
    throw SemaError(expr.loc, "unknown expression node");
}

TypeRef SemaContext::checkCall(CallExpr& call) {
    // Special-case `check(expr)` and `check(expr, type)` for runtime type inspection.
    if (call.callee_name == "check" && !functions_.count("check") &&
        (current_class_.empty() || !classes_[current_class_].methods.count("check"))) {
        if (call.args.size() == 1) {
            TypeRef vt = checkExpr(*call.args[0]);
            if (vt.isVoid()) {
                throw SemaError(call.loc, "cannot check type of a void expression");
            }
            call.resolved_stdlib_module = "basic";
            call.resolved_cpp_name = "type_name";
            call.inferred_type = TypeRef::makeString();
            return call.inferred_type;
        }
        if (call.args.size() == 2) {
            TypeRef vt = checkExpr(*call.args[0]);
            if (vt.isVoid()) {
                throw SemaError(call.loc, "cannot check type of a void expression");
            }
            if (auto* id = dynamic_cast<IdentExpr*>(call.args[1].get())) {
                TypeRef tmp;
                if (!lookupVar(id->name, tmp) && classes_.count(id->name)) {
                    id->is_type_literal = true;
                    id->inferred_type = TypeRef::makeString();
                } else {
                    TypeRef tt = checkExpr(*call.args[1]);
                    if (tt.kind != TypeRef::Kind::String) {
                        throw SemaError(call.args[1]->loc, "second argument to check() must be a type or string");
                    }
                }
            } else {
                TypeRef tt = checkExpr(*call.args[1]);
                if (tt.kind != TypeRef::Kind::String) {
                    throw SemaError(call.args[1]->loc, "second argument to check() must be a type or string");
                }
            }
            call.resolved_stdlib_module = "basic";
            call.resolved_cpp_name = "check_type";
            call.inferred_type = TypeRef::makeBool();
            return call.inferred_type;
        }
        throw SemaError(call.loc, "check() expects 1 or 2 arguments, got " + std::to_string(call.args.size()));
    }

    std::vector<TypeRef> arg_types;
    for (auto& arg : call.args) {
        arg_types.push_back(checkExpr(*arg));
    }

    // Check implicit method call inside class
    if (!current_class_.empty()) {
        const auto& info = classes_[current_class_];
        auto mit = info.methods.find(call.callee_name);
        if (mit != info.methods.end()) {
            const FuncSig* sig = resolveOverload(mit->second, arg_types, call.callee_name, call.loc, false, current_class_);
            call.is_implicit_method = true;
            call.inferred_type = sig->return_type;
            return sig->return_type;
        }
    }

    auto fit = functions_.find(call.callee_name);
    if (fit == functions_.end()) {
        throw SemaError(call.loc, "unknown function '" + call.callee_name + "'" + stdlibHintForSymbol(call.callee_name));
    }
    const FuncSig* sig = resolveOverload(fit->second, arg_types, call.callee_name, call.loc, false, "");
    call.resolved_stdlib_module = sig->stdlib_module;
    call.resolved_cpp_name = sig->cpp_name.empty() ? sig->name : sig->cpp_name;
    call.inferred_type = sig->return_type;
    return sig->return_type;
}

TypeRef SemaContext::checkMethodCall(MethodCallExpr& call) {
    TypeRef ot = checkExpr(*call.object);
    if (ot.kind == TypeRef::Kind::List) {
        call.is_list_method = true;
        return checkListMethod(call, *ot.elem_type);
    }
    if (ot.kind != TypeRef::Kind::Class) {
        throw SemaError(call.loc, "cannot call method '" + call.method + "' on non-class type " + ot.toString());
    }
    std::vector<TypeRef> arg_types;
    for (auto& arg : call.args) {
        arg_types.push_back(checkExpr(*arg));
    }
    const auto& info = classes_[ot.name];
    auto mit = info.methods.find(call.method);
    if (mit == info.methods.end()) {
        throw SemaError(call.loc, "class '" + ot.name + "' has no method '" + call.method + "'");
    }
    const FuncSig* sig = resolveOverload(mit->second, arg_types, call.method, call.loc, true, ot.name);
    call.inferred_type = sig->return_type;
    return sig->return_type;
}

TypeRef SemaContext::checkListMethod(MethodCallExpr& call, const TypeRef& elem_type) {
    std::vector<TypeRef> arg_types;
    for (auto& arg : call.args) {
        arg_types.push_back(checkExpr(*arg));
    }

    const std::string& m = call.method;
    auto expectArity = [&](size_t n) {
        if (arg_types.size() != n) {
            throw SemaError(call.loc, "list method '" + m + "' expects " + std::to_string(n) + " argument(s), got " + std::to_string(arg_types.size()));
        }
    };

    if (m == "len") {
        expectArity(0);
        call.inferred_type = TypeRef::makeInt();
        return call.inferred_type;
    }
    if (m == "isEmpty") {
        expectArity(0);
        call.inferred_type = TypeRef::makeBool();
        return call.inferred_type;
    }
    if (m == "push") {
        expectArity(1);
        if (!isAssignable(elem_type, arg_types[0])) {
            throw SemaError(call.loc, "cannot push " + arg_types[0].toString() + " into list<" + elem_type.toString() + ">");
        }
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    if (m == "pop") {
        expectArity(0);
        call.inferred_type = elem_type;
        return call.inferred_type;
    }
    if (m == "get") {
        expectArity(1);
        if (arg_types[0].kind != TypeRef::Kind::Int) {
            throw SemaError(call.loc, "list.get index must be int");
        }
        call.inferred_type = elem_type;
        return call.inferred_type;
    }
    if (m == "set") {
        expectArity(2);
        if (arg_types[0].kind != TypeRef::Kind::Int) {
            throw SemaError(call.loc, "list.set index must be int");
        }
        if (!isAssignable(elem_type, arg_types[1])) {
            throw SemaError(call.loc, "cannot set " + arg_types[1].toString() + " in list<" + elem_type.toString() + ">");
        }
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    if (m == "contains") {
        expectArity(1);
        if (!isAssignable(elem_type, arg_types[0])) {
            throw SemaError(call.loc, "cannot check contains(" + arg_types[0].toString() + ") on list<" + elem_type.toString() + ">");
        }
        call.inferred_type = TypeRef::makeBool();
        return call.inferred_type;
    }
    if (m == "indexOf") {
        expectArity(1);
        if (!isAssignable(elem_type, arg_types[0])) {
            throw SemaError(call.loc, "cannot call indexOf(" + arg_types[0].toString() + ") on list<" + elem_type.toString() + ">");
        }
        call.inferred_type = TypeRef::makeInt();
        return call.inferred_type;
    }
    if (m == "insert") {
        expectArity(2);
        if (arg_types[0].kind != TypeRef::Kind::Int) {
            throw SemaError(call.loc, "list.insert index must be int");
        }
        if (!isAssignable(elem_type, arg_types[1])) {
            throw SemaError(call.loc, "cannot insert " + arg_types[1].toString() + " into list<" + elem_type.toString() + ">");
        }
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    if (m == "remove") {
        expectArity(1);
        if (!isAssignable(elem_type, arg_types[0])) {
            throw SemaError(call.loc, "cannot remove " + arg_types[0].toString() + " from list<" + elem_type.toString() + ">");
        }
        call.inferred_type = TypeRef::makeBool();
        return call.inferred_type;
    }
    if (m == "removeAt") {
        expectArity(1);
        if (arg_types[0].kind != TypeRef::Kind::Int) {
            throw SemaError(call.loc, "list.removeAt index must be int");
        }
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    if (m == "first" || m == "last") {
        expectArity(0);
        call.inferred_type = elem_type;
        return call.inferred_type;
    }
    if (m == "reverse") {
        expectArity(0);
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    if (m == "sort") {
        expectArity(0);
        if (elem_type.kind != TypeRef::Kind::Int &&
            elem_type.kind != TypeRef::Kind::Float &&
            elem_type.kind != TypeRef::Kind::Bool &&
            elem_type.kind != TypeRef::Kind::String) {
            throw SemaError(call.loc, "list.sort() requires primitive element type (int, float, bool, string), got " + elem_type.toString());
        }
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    if (m == "slice") {
        expectArity(2);
        if (arg_types[0].kind != TypeRef::Kind::Int || arg_types[1].kind != TypeRef::Kind::Int) {
            throw SemaError(call.loc, "list.slice(start, count) expects int arguments");
        }
        call.inferred_type = TypeRef::makeList(elem_type);
        return call.inferred_type;
    }
    if (m == "clear") {
        expectArity(0);
        call.inferred_type = TypeRef::makeVoid();
        return call.inferred_type;
    }
    throw SemaError(call.loc, "unknown list method '" + m + "'");
}

} // namespace cath
