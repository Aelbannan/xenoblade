// AST fact extractor for tools/coop/enum_scan.
// Reads one TU using a FixedCompilationDatabase (flags supplied by scan.py from
// compile_commands.json) and writes compact NDJSON facts to stdout.
#include "clang/AST/ASTContext.h"
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/Decl.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Lex/Lexer.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#include "clang/UnifiedSymbolResolution/USRGeneration.h"
#include "llvm/ADT/SmallString.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/raw_ostream.h"

#include <cstdint>
#include <set>
#include <string>
#include <vector>

using namespace clang;
using namespace clang::tooling;

namespace {

std::string gRootDir;
std::vector<std::string> gProjectPrefixes;

std::string js(const std::string &s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            } else {
                out.push_back((char)c);
            }
        }
    }
    return out;
}

std::string declUSR(const Decl *D) {
    if (!D) return "";
    SmallString<160> buf;
    if (clang::index::generateUSRForDecl(D->getCanonicalDecl(), buf))
        return "";
    return buf.str().str();
}

bool hasPrefix(const std::string &file, const std::string &prefix) {
    std::string needle = "/" + prefix;
    return file.find(needle) != std::string::npos ||
           (file.rfind(prefix, 0) == 0);
}

class ExtractVisitor : public RecursiveASTVisitor<ExtractVisitor> {
public:
    explicit ExtractVisitor(CompilerInstance &CI)
        : CI(CI), Ctx(CI.getASTContext()), SM(CI.getSourceManager()) {}

    bool shouldVisitTemplateInstantiations() const { return true; }

    bool VisitFieldDecl(FieldDecl *FD) {
        if (!FD || FD->isImplicit()) return true;
        std::string file = fileFor(FD->getLocation());
        if (!isProject(file)) return true;
        std::string key = declUSR(FD);
        if (key.empty()) return true;
        if (const ConstantArrayType *CAT = Ctx.getAsConstantArrayType(FD->getType())) {
            QualType ET = CAT->getElementType();
            TypeInfo ti = typeInfo(ET);
            unsigned len = (unsigned)CAT->getSize().getZExtValue();
            std::string ty = ET.getAsString(Ctx.getPrintingPolicy());
            std::string canon = ET.getCanonicalType().getAsString();
            std::string full = FD->getType().getAsString(Ctx.getPrintingPolicy());
            emitDecl(key, "field_array", FD->getNameAsString(), qualifiedName(FD),
                     file, FD, ti, ty, canon, false, 0, ti.isEnum,
                     "array_type=" + full, len);
            return true;
        }
        TypeInfo ti = typeInfo(FD->getType());
        if (!ti.isInt) return true;
        unsigned bw = 0;
        if (FD->isBitField()) {
            if (!FD->getBitWidth() || FD->getBitWidth()->isValueDependent()) return true;
            bw = FD->getBitWidthValue();
        }
        std::string ty = FD->getType().getAsString(Ctx.getPrintingPolicy());
        std::string canon = FD->getType().getCanonicalType().getAsString();
        emitDecl(key, "field", FD->getNameAsString(), qualifiedName(FD), file, FD, ti,
                 ty, canon, FD->isBitField(), bw, ti.isEnum, "");
        return true;
    }

    bool VisitParmVarDecl(ParmVarDecl *PVD) {
        if (!PVD || PVD->isImplicit()) return true;
        const FunctionDecl *FD = dyn_cast<FunctionDecl>(PVD->getDeclContext());
        if (!FD) return true;
        std::string fkey = functionKey(FD);
        if (fkey.empty()) return true;
        std::string file = fileFor(FD->getLocation());
        if (!isProject(file)) return true;
        TypeInfo ti = typeInfo(PVD->getType());
        if (!ti.isInt) return true;
        int idx = -1;
        for (unsigned i = 0; i < FD->getNumParams(); ++i) {
            if (FD->getParamDecl(i) == PVD) { idx = (int)i; break; }
        }
        if (idx < 0) return true;
        std::string key = fkey + "#p" + std::to_string(idx);
        std::string qname = FD->getQualifiedNameAsString() + "::param" + std::to_string(idx);
        std::string name = PVD->getNameAsString();
        std::string ty = PVD->getType().getAsString(Ctx.getPrintingPolicy());
        std::string canon = PVD->getType().getCanonicalType().getAsString();
        emitDecl(key, "param", name, qname, file, PVD, ti, ty, canon, false, 0, ti.isEnum, "");
        return true;
    }

    bool VisitFunctionDecl(FunctionDecl *FD) {
        if (!FD || FD->isImplicit()) return true;
        if (FD->isDependentContext()) return true;
        if (isa<CXXConstructorDecl>(FD) || isa<CXXDestructorDecl>(FD)) return true;
        std::string file = fileFor(FD->getLocation());
        if (!isProject(file)) return true;
        QualType RT = FD->getReturnType();
        if (RT->isVoidType()) return true;
        TypeInfo ti = typeInfo(RT);
        if (!ti.isInt) return true;
        std::string fkey = functionKey(FD);
        if (fkey.empty()) return true;
        std::string key = fkey + "#ret";
        std::string qname = FD->getQualifiedNameAsString() + "::return";
        std::string ty = RT.getAsString(Ctx.getPrintingPolicy());
        std::string canon = RT.getCanonicalType().getAsString();
        bool isVirtual = false;
        if (const CXXMethodDecl *MD = dyn_cast<CXXMethodDecl>(FD))
            isVirtual = MD->isVirtual();
        emitDecl(key, "return", "return", qname, file, FD, ti, ty, canon,
                 false, 0, ti.isEnum, "", 0, isVirtual);
        return true;
    }

    bool VisitVarDecl(VarDecl *VD) {
        if (!VD || VD->isImplicit()) return true;
        if (isa<ParmVarDecl>(VD)) return true;
        bool isLocal = VD->isLocalVarDecl();
        const FunctionDecl *FD = isLocal ? dyn_cast<FunctionDecl>(VD->getDeclContext()) : nullptr;
        std::string file = isLocal ? (FD ? fileFor(FD->getLocation()) : "")
                                   : fileFor(VD->getLocation());
        if (file.empty() || !isProject(file)) return true;

        if (VD->hasInit()) {
            const ConstantArrayType *CAT = Ctx.getAsConstantArrayType(VD->getType());
            if (CAT && !isCharType(CAT->getElementType())) {
                std::vector<int64_t> vals;
                if (const InitListExpr *ILE = dyn_cast<InitListExpr>(VD->getInit())) {
                    for (unsigned i = 0; i < ILE->getNumInits(); ++i) {
                        int64_t v; bool uns = false;
                        if (evalInt(ILE->getInit(i), v, uns)) vals.push_back(v);
                    }
                }
                if (vals.size() >= 2) {
                    emitConstSet(declUSR(VD), VD->getNameAsString(), qualifiedName(VD),
                                 fileFor(VD->getLocation()), lineFor(VD->getLocation()), vals);
                }
            }
        }

        if (const ArrayType *AT = Ctx.getAsArrayType(VD->getType())) {
            QualType ET = AT->getElementType();
            TypeInfo eti = typeInfo(ET);
            unsigned len = 0;
            if (const ConstantArrayType *CAT = dyn_cast<ConstantArrayType>(AT))
                len = (unsigned)CAT->getSize().getZExtValue();
            std::string key = isLocal ? localKey(VD) : declUSR(VD);
            if (!key.empty()) {
                std::string ty = ET.getAsString(Ctx.getPrintingPolicy());
                std::string canon = ET.getCanonicalType().getAsString();
                std::string full = VD->getType().getAsString(Ctx.getPrintingPolicy());
                std::string qname = isLocal
                    ? (FD->getQualifiedNameAsString() + "::" + VD->getNameAsString())
                    : qualifiedName(VD);
                emitDecl(key, isLocal ? "local_array" : "global_array",
                         VD->getNameAsString(), qname, file, VD, eti, ty, canon,
                         false, 0, eti.isEnum, "array_type=" + full, len);
            }
            return true;
        }

        if (isLocal) {
            if (!FD) return true;
            TypeInfo ti = typeInfo(VD->getType());
            if (!ti.isInt) return true;
            std::string key = localKey(VD);
            if (key.empty()) return true;
            std::string qname = FD->getQualifiedNameAsString() + "::" + VD->getNameAsString();
            std::string ty = VD->getType().getAsString(Ctx.getPrintingPolicy());
            std::string canon = VD->getType().getCanonicalType().getAsString();
            emitDecl(key, "local", VD->getNameAsString(), qname, file, VD, ti, ty, canon,
                     false, 0, ti.isEnum, "");
            if (Expr *Init = VD->getInit())
                recordInit(key, Init, VD->getLocation(), "init");
            return true;
        }

        TypeInfo ti = typeInfo(VD->getType());
        if (ti.isInt) {
            std::string key = declUSR(VD);
            if (!key.empty()) {
                std::string qname = qualifiedName(VD);
                std::string ty = VD->getType().getAsString(Ctx.getPrintingPolicy());
                std::string canon = VD->getType().getCanonicalType().getAsString();
                emitDecl(key, "global", VD->getNameAsString(), qname, file, VD, ti, ty, canon,
                         false, 0, ti.isEnum, "");
                if (Expr *Init = VD->getInit())
                    recordInit(key, Init, VD->getLocation(), "init");
            }
        }
        return true;
    }

    bool VisitEnumDecl(EnumDecl *ED) {
        if (!ED || !ED->isCompleteDefinition()) return true;
        std::string file = fileFor(ED->getLocation());
        if (!isRepoFile(file) && !isProject(file)) return true;
        std::string key = declUSR(ED);
        if (key.empty()) return true;
        std::string qname = ED->getQualifiedNameAsString();
        std::string vals;
        for (const EnumConstantDecl *ECD : ED->enumerators()) {
            if (!vals.empty()) vals += ",";
            llvm::APSInt IV = ECD->getInitVal();
            vals += "{\"name\":\"" + js(ECD->getNameAsString()) + "\",\"value\":";
            vals += apsIntJson(IV);
            vals += "}";
        }
        llvm::outs() << "{\"t\":\"enum\",\"usr\":\"" << js(key)
                     << "\",\"name\":\"" << js(ED->getNameAsString())
                     << "\",\"qname\":\"" << js(qname)
                     << "\",\"file\":\"" << js(file)
                     << "\",\"line\":" << lineFor(ED->getLocation())
                     << ",\"in_project\":" << (isProject(file) ? "true" : "false")
                     << ",\"values\":[" << vals << "]}\n";
        return true;
    }

    bool VisitMemberExpr(MemberExpr *ME) {
        if (!ME) return true;
        const ValueDecl *D = ME->getMemberDecl();
        if (!D || !isIntType(D->getType())) return true;
        std::string key = memberKey(ME);
        if (key.empty()) return true;
        emitUse(key, "read", false, 0, false, ME->getExprLoc(), nullptr);
        return true;
    }

    bool VisitDeclRefExpr(DeclRefExpr *DR) {
        if (!DR) return true;
        const ValueDecl *D = DR->getDecl();
        if (!D || isa<EnumConstantDecl>(D)) return true;
        if (!isIntType(D->getType())) return true;
        std::string key = declKey(D);
        if (key.empty()) return true;
        emitUse(key, "read", false, 0, false, DR->getExprLoc(), nullptr);
        return true;
    }

    bool VisitBinaryOperator(BinaryOperator *BO) {
        if (!BO) return true;
        BinaryOperatorKind K = BO->getOpcode();
        auto lhsKeys = lvalueKeys(BO->getLHS());
        auto rhsRefs = intRefs(BO->getRHS());
        auto lhsRefs = intRefs(BO->getLHS());

        int64_t lv = 0, rv = 0;
        bool lu = false, ru = false;
        bool lc = evalInt(BO->getLHS(), lv, lu);
        bool rc = evalInt(BO->getRHS(), rv, ru);

        if (BO->isAssignmentOp()) {
            if (K == BO_Assign) {
                if (rc) {
                    for (auto &k : lhsKeys)
                        emitUse(k, "assign", true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
                } else {
                    for (auto &k : lhsKeys)
                        for (auto &s : rhsRefs)
                            emitEdge(s, k, "assign", BO->getOperatorLoc());
                }
            } else if (K == BO_OrAssign || K == BO_AndAssign || K == BO_XorAssign) {
                const char *op = (K == BO_OrAssign) ? "bitor" :
                                 (K == BO_AndAssign ? "bitand" : "bitxor");
                if (rc) {
                    for (auto &k : lhsKeys)
                        emitUse(k, op, true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
                } else {
                    auto brhs = bitOpRefs(BO->getRHS());
                    for (auto &k : lhsKeys) {
                        emitUse(k, op, false, 0, false, BO->getOperatorLoc(), nullptr);
                        for (auto &s : brhs) {
                            emitUse(s, op, false, 0, false, BO->getOperatorLoc(), nullptr);
                            emitEdge(s, k, op, BO->getOperatorLoc());
                        }
                    }
                }
            } else {
                if (rc) {
                    for (auto &k : lhsKeys)
                        emitUse(k, "arith", true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
                } else {
                    for (auto &k : lhsKeys) {
                        emitUse(k, "arith", false, 0, false, BO->getOperatorLoc(), nullptr);
                        for (auto &s : rhsRefs)
                            emitEdge(s, k, "arith", BO->getOperatorLoc());
                    }
                }
            }
            return true;
        }

        if (K == BO_EQ || K == BO_NE || K == BO_LT || K == BO_GT || K == BO_LE ||
            K == BO_GE) {
            const char *opname = "cmp";
            switch (K) {
            case BO_EQ: opname = "eq"; break;
            case BO_NE: opname = "ne"; break;
            case BO_LT: opname = "lt"; break;
            case BO_GT: opname = "gt"; break;
            case BO_LE: opname = "le"; break;
            case BO_GE: opname = "ge"; break;
            default: break;
            }
            if (rc) {
                for (auto &k : lhsRefs)
                    emitUse(k, opname, true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
            }
            if (lc) {
                for (auto &k : rhsRefs)
                    emitUse(k, opname, true, lv, lu, BO->getOperatorLoc(), BO->getLHS());
            }
            if (!lc && !rc) {
                for (auto &a : lhsRefs)
                    for (auto &b : rhsRefs)
                        emitEdge(a, b, opname, BO->getOperatorLoc());
            }
            return true;
        }

        if (K == BO_And || K == BO_Or || K == BO_Xor) {
            if (K == BO_And && rc) {
                Expr *LS = strip(BO->getLHS());
                if (const BinaryOperator *Sh = dyn_cast_or_null<BinaryOperator>(LS)) {
                    if (Sh->getOpcode() == BO_Shr) {
                        int64_t sv = 0; bool su = false;
                        if (evalInt(Sh->getRHS(), sv, su)) {
                            for (auto &k : intRefs(Sh->getLHS()))
                                emitUse(k, "packed", true, rv, ru, BO->getOperatorLoc(),
                                        BO->getRHS(), true, sv);
                            return true;
                        }
                    }
                }
            }
            const char *op = (K == BO_And) ? "bitand" : (K == BO_Or ? "bitor" : "bitxor");
            auto lhsBitRefs = bitOpRefs(BO->getLHS());
            auto rhsBitRefs = bitOpRefs(BO->getRHS());
            if (rc) {
                for (auto &k : lhsBitRefs)
                    emitUse(k, op, true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
            }
            if (lc) {
                for (auto &k : rhsBitRefs)
                    emitUse(k, op, true, lv, lu, BO->getOperatorLoc(), BO->getLHS());
            }
            if (!lc && !rc) {
                for (auto &k : lhsBitRefs)
                    emitUse(k, op, false, 0, false, BO->getOperatorLoc(), nullptr);
                for (auto &k : rhsBitRefs)
                    emitUse(k, op, false, 0, false, BO->getOperatorLoc(), nullptr);
                for (auto &a : lhsBitRefs)
                    for (auto &b : rhsBitRefs)
                        emitEdge(a, b, op, BO->getOperatorLoc());
            }
            return true;
        }

        if (K == BO_Shl || K == BO_Shr) {
            if (K == BO_Shl && lc && !rc) {
                for (auto &k : rhsRefs)
                    emitUse(k, "bit_index", true, lv, lu, BO->getOperatorLoc(), BO->getLHS());
            } else if (rc) {
                for (auto &k : lhsRefs)
                    emitUse(k, "shift", true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
            } else if (!lc && !rc) {
                for (auto &k : lhsRefs)
                    emitUse(k, "shift", false, 0, false, BO->getOperatorLoc(), nullptr);
            }
            return true;
        }

        if (BO->isAdditiveOp() || BO->isMultiplicativeOp() || K == BO_Rem) {
            if (rc) {
                for (auto &k : lhsRefs)
                    emitUse(k, "arith", true, rv, ru, BO->getOperatorLoc(), BO->getRHS());
            }
            if (lc) {
                for (auto &k : rhsRefs)
                    emitUse(k, "arith", true, lv, lu, BO->getOperatorLoc(), BO->getLHS());
            }
            if (!lc && !rc) {
                for (auto &k : lhsRefs)
                    emitUse(k, "arith", false, 0, false, BO->getOperatorLoc(), nullptr);
                for (auto &k : rhsRefs)
                    emitUse(k, "arith", false, 0, false, BO->getOperatorLoc(), nullptr);
            }
        }
        return true;
    }

    bool VisitUnaryOperator(UnaryOperator *UO) {
        if (!UO) return true;
        if (UO->isIncrementDecrementOp()) {
            for (auto &k : intRefs(UO->getSubExpr()))
                emitUse(k, "incdec", false, 0, false, UO->getOperatorLoc(), nullptr);
        } else if (UO->getOpcode() == UO_Minus) {
            for (auto &k : intRefs(UO->getSubExpr()))
                emitUse(k, "arith", false, 0, false, UO->getOperatorLoc(), nullptr);
        }
        return true;
    }

    bool VisitSwitchStmt(SwitchStmt *SS) {
        if (!SS) return true;
        auto keys = intRefs(SS->getCond());
        for (auto &k : keys)
            emitUse(k, "switch", false, 0, false, SS->getSwitchLoc(), nullptr);
        for (SwitchCase *SC = SS->getSwitchCaseList(); SC; SC = SC->getNextSwitchCase()) {
            if (CaseStmt *CS = dyn_cast<CaseStmt>(SC)) {
                int64_t v; bool u = false;
                if (evalInt(CS->getLHS(), v, u)) {
                    for (auto &k : keys)
                        emitUse(k, "switch_case", true, v, u, CS->getCaseLoc(), CS->getLHS());
                }
            }
        }
        return true;
    }

    bool VisitCallExpr(CallExpr *CE) {
        if (!CE) return true;
        FunctionDecl *FD = CE->getDirectCallee();
        if (!FD) {
            if (CXXMemberCallExpr *MCE = dyn_cast<CXXMemberCallExpr>(CE))
                FD = MCE->getMethodDecl();
        }
        if (!FD) return true;
        const FunctionDecl *Canon = FD->getCanonicalDecl();
        if (!Canon) return true;
        if (!isProject(fileFor(Canon->getLocation()))) return true;
        unsigned argOffset = 0;
        if (isa<CXXOperatorCallExpr>(CE) && isa<CXXMethodDecl>(Canon) &&
            !cast<CXXMethodDecl>(Canon)->isStatic())
            argOffset = 1;
        for (unsigned i = 0; i < CE->getNumArgs(); ++i) {
            if (i < argOffset) continue;
            unsigned pi = i - argOffset;
            if (pi >= Canon->getNumParams()) break;
            const ParmVarDecl *P = Canon->getParamDecl(pi);
            if (!P || !isIntType(P->getType())) continue;
            std::string pkey = functionKey(Canon) + "#p" + std::to_string(pi);
            Expr *Arg = CE->getArg(i);
            int64_t v; bool u = false;
            if (evalInt(Arg, v, u)) {
                emitUse(pkey, "call_arg", true, v, u, Arg->getExprLoc(), Arg);
            } else {
                for (auto &s : intRefs(Arg))
                    emitEdge(s, pkey, "arg", Arg->getExprLoc());
            }
        }
        return true;
    }

    bool VisitCXXConstructExpr(CXXConstructExpr *CE) {
        if (!CE) return true;
        const CXXConstructorDecl *Ctor = CE->getConstructor();
        if (!Ctor) return true;
        const CXXConstructorDecl *Canon =
            dyn_cast<CXXConstructorDecl>(Ctor->getCanonicalDecl());
        if (!Canon) return true;
        if (!isProject(fileFor(Canon->getLocation()))) return true;
        for (unsigned i = 0; i < CE->getNumArgs(); ++i) {
            if (i >= Canon->getNumParams()) break;
            const ParmVarDecl *P = Canon->getParamDecl(i);
            if (!P || !isIntType(P->getType())) continue;
            std::string pkey = functionKey(Canon) + "#p" + std::to_string(i);
            Expr *Arg = CE->getArg(i);
            int64_t v; bool u = false;
            if (evalInt(Arg, v, u)) {
                emitUse(pkey, "call_arg", true, v, u, Arg->getExprLoc(), Arg);
            } else {
                for (auto &s : intRefs(Arg))
                    emitEdge(s, pkey, "arg", Arg->getExprLoc());
            }
        }
        return true;
    }

    bool VisitReturnStmt(ReturnStmt *RS) {
        if (!RS || fnStack.empty()) return true;
        FunctionDecl *FD = fnStack.back();
        if (FD->isImplicit() || FD->isDependentContext()) return true;
        if (!isProject(fileFor(FD->getLocation()))) return true;
        QualType RT = FD->getReturnType();
        if (!isIntType(RT)) return true;
        std::string fkey = functionKey(FD);
        if (fkey.empty()) return true;
        std::string rkey = fkey + "#ret";
        Expr *E = RS->getRetValue();
        if (!E) return true;
        int64_t v; bool u = false;
        if (evalInt(E, v, u)) {
            emitUse(rkey, "return", true, v, u, RS->getReturnLoc(), E);
        } else {
            for (auto &s : intRefs(E))
                emitEdge(s, rkey, "return", RS->getReturnLoc());
        }
        return true;
    }

    bool TraverseConstructorInitializer(CXXCtorInitializer *Init) {
        if (Init) {
            const FieldDecl *FD = Init->getAnyMember();
            if (FD) {
                std::string key = declUSR(FD);
                if (!key.empty() && isProject(fileFor(FD->getLocation())) &&
                    isIntType(FD->getType())) {
                    Expr *E = Init->getInit();
                    if (E) {
                        int64_t v; bool u = false;
                        if (evalInt(E, v, u)) {
                            emitUse(key, "assign", true, v, u, E->getExprLoc(), E);
                        } else {
                            for (auto &s : intRefs(E))
                                emitEdge(s, key, "assign", E->getExprLoc());
                        }
                    }
                }
            }
        }
        return RecursiveASTVisitor::TraverseConstructorInitializer(Init);
    }

    bool TraverseDecl(Decl *D) {
        if (FunctionDecl *FD = dyn_cast_or_null<FunctionDecl>(D)) {
            fnStack.push_back(FD);
            bool r = RecursiveASTVisitor::TraverseDecl(D);
            fnStack.pop_back();
            return r;
        }
        return RecursiveASTVisitor::TraverseDecl(D);
    }

private:
    struct TypeInfo {
        bool isInt = false;
        bool isEnum = false;
        bool isVolatile = false;
        bool isConst = false;
        unsigned width = 0;
        std::string sign;
    };

    CompilerInstance &CI;
    ASTContext &Ctx;
    SourceManager &SM;
    std::vector<FunctionDecl *> fnStack;

    std::string normalizePath(const std::string &f) const {
        if (f.empty()) return f;
        SmallString<256> p(f);
        llvm::sys::path::remove_dots(p, true);
        return p.str().str();
    }

    std::string fileFor(SourceLocation loc) const {
        if (loc.isInvalid()) return "";
        loc = SM.getSpellingLoc(loc);
        PresumedLoc PL = SM.getPresumedLoc(loc);
        if (!PL.isValid()) return "";
        std::string f = PL.getFilename();
        if (!f.empty() && f[0] != '/' && !gRootDir.empty())
            f = gRootDir + "/" + f;
        return normalizePath(f);
    }

    std::string fileForUse(SourceLocation loc) const {
        if (loc.isInvalid()) return "";
        loc = SM.getExpansionLoc(loc);
        PresumedLoc PL = SM.getPresumedLoc(loc);
        if (!PL.isValid()) return "";
        std::string f = PL.getFilename();
        if (!f.empty() && f[0] != '/' && !gRootDir.empty())
            f = gRootDir + "/" + f;
        return normalizePath(f);
    }

    unsigned lineFor(SourceLocation loc) const {
        if (loc.isInvalid()) return 0;
        loc = SM.getSpellingLoc(loc);
        PresumedLoc PL = SM.getPresumedLoc(loc);
        return PL.isValid() ? PL.getLine() : 0;
    }

    unsigned colFor(SourceLocation loc) const {
        if (loc.isInvalid()) return 0;
        loc = SM.getSpellingLoc(loc);
        PresumedLoc PL = SM.getPresumedLoc(loc);
        return PL.isValid() ? PL.getColumn() : 0;
    }

    unsigned lineForUse(SourceLocation loc) const {
        if (loc.isInvalid()) return 0;
        loc = SM.getExpansionLoc(loc);
        PresumedLoc PL = SM.getPresumedLoc(loc);
        return PL.isValid() ? PL.getLine() : 0;
    }

    unsigned colForUse(SourceLocation loc) const {
        if (loc.isInvalid()) return 0;
        loc = SM.getExpansionLoc(loc);
        PresumedLoc PL = SM.getPresumedLoc(loc);
        return PL.isValid() ? PL.getColumn() : 0;
    }

    bool isProject(const std::string &file) const {
        if (file.empty()) return false;
        for (const auto &p : gProjectPrefixes) {
            if (hasPrefix(file, p)) return true;
        }
        return false;
    }

    bool isRepoFile(const std::string &file) const {
        return hasPrefix(file, "src/") || hasPrefix(file, "libs/") ||
               hasPrefix(file, "include/");
    }

    bool isCharType(QualType QT) const {
        // Exclude plain char and wchar_t tables/arrays from const-set inference;
        // keep explicit u8/s8 (unsigned/signed char) typedefs.
        QT = QT.getCanonicalType();
        const BuiltinType *BT = QT->getAs<BuiltinType>();
        if (!BT) return false;
        switch (BT->getKind()) {
        case BuiltinType::Char_S:
        case BuiltinType::Char_U:
        case BuiltinType::WChar_S:
        case BuiltinType::WChar_U:
            return true;
        default:
            return false;
        }
    }

    TypeInfo typeInfo(QualType QT) const {
        TypeInfo ti;
        if (QT.isNull()) return ti;
        bool vol = QT.isVolatileQualified();
        bool con = QT.isConstQualified();
        QT = QT.getCanonicalType();
        if (QT->isDependentType() || QT->isIncompleteType() || QT->isBooleanType())
            return ti;
        if (const BuiltinType *BT = QT->getAs<BuiltinType>()) {
            switch (BT->getKind()) {
            case BuiltinType::Char_S:
            case BuiltinType::Char_U:
            case BuiltinType::WChar_S:
            case BuiltinType::WChar_U:
                return ti; // plain char / wchar_t are not enum candidates
            default:
                break;
            }
        }
        ti.isEnum = QT->isEnumeralType();
        if (!(QT->isIntegerType() || ti.isEnum)) return ti;
        ti.isInt = true;
        ti.isVolatile = vol;
        ti.isConst = con;
        ti.width = (unsigned)(Ctx.getTypeSize(QT) / 8);
        if (QT->isSignedIntegerType() || QT->isSignedIntegerOrEnumerationType())
            ti.sign = "signed";
        else if (QT->isUnsignedIntegerType() || QT->isUnsignedIntegerOrEnumerationType())
            ti.sign = "unsigned";
        else
            ti.sign = "other";
        return ti;
    }

    bool isIntType(QualType QT) const {
        return typeInfo(QT).isInt;
    }

    std::string qualifiedName(const NamedDecl *ND) const {
        if (!ND) return "";
        return ND->getQualifiedNameAsString();
    }

    std::string functionKey(const FunctionDecl *FD) const {
        if (!FD) return "";
        return declUSR(FD);
    }

    std::string relProjectFile(const std::string &f) const {
        if (!gRootDir.empty() && f.rfind(gRootDir + "/", 0) == 0)
            return f.substr(gRootDir.size() + 1);
        return f;
    }

    std::string localKey(const VarDecl *VD) const {
        const FunctionDecl *FD = dyn_cast<FunctionDecl>(VD->getDeclContext());
        if (!FD) return declUSR(VD);
        std::string fkey = functionKey(FD);
        if (fkey.empty()) return "";
        SourceLocation L = VD->getCanonicalDecl()->getLocation();
        return fkey + "#v@" + relProjectFile(fileFor(L)) + ":" + std::to_string(lineFor(L)) + ":" +
               std::to_string(colFor(L)) + ":" + VD->getNameAsString();
    }

    std::string declKey(const ValueDecl *D) const {
        if (!D) return "";
        if (isa<FieldDecl>(D)) {
            if (!isProject(fileFor(D->getLocation()))) return "";
            return declUSR(D);
        }
        if (isa<EnumConstantDecl>(D)) return "";
        if (const ParmVarDecl *PVD = dyn_cast<ParmVarDecl>(D)) {
            const FunctionDecl *FD = dyn_cast<FunctionDecl>(PVD->getDeclContext());
            if (!FD) return "";
            if (!isProject(fileFor(FD->getLocation()))) return "";
            int idx = -1;
            for (unsigned i = 0; i < FD->getNumParams(); ++i) {
                if (FD->getParamDecl(i) == PVD) { idx = (int)i; break; }
            }
            if (idx < 0) return "";
            return functionKey(FD) + "#p" + std::to_string(idx);
        }
        if (const VarDecl *VD = dyn_cast<VarDecl>(D)) {
            if (VD->isLocalVarDecl()) {
                const FunctionDecl *FD = dyn_cast<FunctionDecl>(VD->getDeclContext());
                if (!FD) return "";
                if (!isProject(fileFor(FD->getLocation()))) return "";
                return localKey(VD);
            }
            if (!isProject(fileFor(VD->getLocation()))) return "";
            return declUSR(VD);
        }
        return "";
    }

    std::string arrayRootKey(Expr *E) const {
        E = strip(E);
        if (!E) return "";
        if (MemberExpr *ME = dyn_cast<MemberExpr>(E)) {
            const ValueDecl *D = ME->getMemberDecl();
            if (D && isa<FieldDecl>(D) && isProject(fileFor(D->getLocation())))
                return declUSR(D);
            return "";
        }
        if (DeclRefExpr *DR = dyn_cast<DeclRefExpr>(E)) {
            const ValueDecl *D = DR->getDecl();
            if (D && isProject(fileFor(D->getLocation())))
                return declKey(D);
        }
        return "";
    }

    std::string arrayIndexSuffix(ArraySubscriptExpr *ASE) const {
        int64_t idx; bool u = false;
        if (evalInt(ASE->getIdx(), idx, u)) return "[@" + std::to_string(idx) + "]";
        return "[@?]";
    }

    bool arrayElementIsInt(ArraySubscriptExpr *ASE) const {
        if (!ASE) return false;
        QualType BT = strip(ASE->getBase())->getType();
        if (const ConstantArrayType *CAT = Ctx.getAsConstantArrayType(BT))
            return isIntType(CAT->getElementType());
        if (const ArrayType *AT = Ctx.getAsArrayType(BT))
            return isIntType(AT->getElementType());
        return false;
    }

    std::string arrayElementKey(ArraySubscriptExpr *ASE) const {
        if (!ASE) return "";
        std::string root = arrayRootKey(ASE->getBase());
        if (root.empty()) return "";
        return root + arrayIndexSuffix(ASE);
    }

    std::string memberKey(MemberExpr *ME) const {
        const ValueDecl *D = ME->getMemberDecl();
        if (!D || !isa<FieldDecl>(D)) return "";
        std::string base = declUSR(D);
        if (base.empty() || !isProject(fileFor(D->getLocation()))) return "";
        Expr *B = strip(ME->getBase());
        if (ArraySubscriptExpr *ASE = dyn_cast_or_null<ArraySubscriptExpr>(B)) {
            std::string arr = arrayRootKey(ASE->getBase());
            if (!arr.empty())
                return arr + arrayIndexSuffix(ASE) + "#" + base;
            return base + arrayIndexSuffix(ASE);
        }
        return base;
    }

    Expr *strip(Expr *E) const {
        while (E) {
            if (ParenExpr *P = dyn_cast<ParenExpr>(E)) E = P->getSubExpr();
            else if (FullExpr *F = dyn_cast<FullExpr>(E)) E = F->getSubExpr();
            else if (CastExpr *C = dyn_cast<CastExpr>(E)) E = C->getSubExpr();
            else break;
        }
        return E;
    }

    bool evalInt(const Expr *E, int64_t &out, bool &isUnsigned) const {
        if (!E) return false;
        Expr::EvalResult R;
        if (!const_cast<Expr *>(E)->EvaluateAsInt(R, Ctx, Expr::SE_NoSideEffects))
            return false;
        const llvm::APSInt &V = R.Val.getInt();
        if (V.getBitWidth() > 64) return false;
        isUnsigned = V.isUnsigned();
        out = isUnsigned ? (int64_t)V.getZExtValue() : V.getSExtValue();
        return true;
    }

    std::string apsIntJson(const llvm::APSInt &V) const {
        if (V.getBitWidth() > 64) return "0";
        if (V.isUnsigned()) return std::to_string((uint64_t)V.getZExtValue());
        return std::to_string(V.getSExtValue());
    }

    std::string macroName(const Expr *E) const {
        if (!E) return "";
        SourceLocation loc = E->getExprLoc();
        if (!loc.isMacroID()) return "";
        StringRef n = Lexer::getImmediateMacroName(loc, SM, CI.getLangOpts());
        return n.str();
    }

    void enumProvenance(const Expr *E, std::string &enumUsr, std::string &enumConst) const {
        if (!E) return;
        E = strip(const_cast<Expr *>(E));
        const DeclRefExpr *DR = dyn_cast_or_null<DeclRefExpr>(E);
        if (!DR) return;
        const EnumConstantDecl *ECD = dyn_cast<EnumConstantDecl>(DR->getDecl());
        if (!ECD) return;
        enumConst = ECD->getNameAsString();
        if (const EnumDecl *ED = dyn_cast<EnumDecl>(ECD->getDeclContext()))
            enumUsr = declUSR(ED);
    }

    void emitDecl(const std::string &key, const std::string &kind, const std::string &name,
                  const std::string &qname, const std::string &file, const Decl *D,
                  TypeInfo ti, const std::string &ty, const std::string &canon,
                  bool bitfield, unsigned bitwidth, bool isEnum, const std::string &extra,
                  int arrayLen = 0, bool isVirtual = false) {
        unsigned line = 0, col = 0;
        if (D) {
            line = lineFor(D->getLocation());
            col = colFor(D->getLocation());
        }
        bool isDef = true;
        if (auto *FD = dyn_cast_or_null<FunctionDecl>(D))
            isDef = FD->isThisDeclarationADefinition();
        else if (auto *P = dyn_cast_or_null<ParmVarDecl>(D)) {
            if (auto *FD = dyn_cast<FunctionDecl>(P->getDeclContext()))
                isDef = FD->isThisDeclarationADefinition();
        } else if (auto *VD = dyn_cast_or_null<VarDecl>(D))
            isDef = VD->isThisDeclarationADefinition();
        llvm::outs() << "{\"t\":\"decl\",\"usr\":\"" << js(key)
                     << "\",\"kind\":\"" << js(kind)
                     << "\",\"name\":\"" << js(name)
                     << "\",\"qname\":\"" << js(qname)
                     << "\",\"file\":\"" << js(file)
                     << "\",\"line\":" << line
                     << ",\"col\":" << col
                     << ",\"type\":\"" << js(ty)
                     << "\",\"canonical\":\"" << js(canon)
                     << "\",\"width\":" << ti.width
                     << ",\"sign\":\"" << js(ti.sign)
                     << "\",\"is_enum\":" << ((isEnum || ti.isEnum) ? "true" : "false")
                     << ",\"bitfield\":" << (bitfield ? "true" : "false")
                     << ",\"bitwidth\":" << bitwidth
                     << ",\"in_project\":true"
                     << ",\"volatile\":" << (ti.isVolatile ? "true" : "false")
                     << ",\"const\":" << (ti.isConst ? "true" : "false")
                     << ",\"virtual\":" << (isVirtual ? "true" : "false")
                     << ",\"is_def\":" << (isDef ? "true" : "false");
        if (arrayLen > 0) llvm::outs() << ",\"array_len\":" << arrayLen;
        if (!extra.empty()) llvm::outs() << ",\"extra\":\"" << js(extra) << "\"";
        llvm::outs() << "}\n";
    }

    void emitUse(const std::string &key, const std::string &op, bool hasVal, int64_t val,
                 bool isUnsigned, SourceLocation loc, const Expr *constExpr = nullptr,
                 bool hasShift = false, int64_t shift = 0) {
        if (key.empty()) return;
        std::string file = fileForUse(loc);
        unsigned line = lineForUse(loc);
        unsigned col = colForUse(loc);
        std::string mac = constExpr ? macroName(constExpr) : "";
        if (mac.empty() && loc.isMacroID()) {
            StringRef n = Lexer::getImmediateMacroName(loc, SM, CI.getLangOpts());
            mac = n.str();
        }
        std::string enumUsr, enumConst;
        bool domainOp = op == "assign" || op == "init" || op == "eq" || op == "ne" ||
                        op == "switch_case" || op == "call_arg" || op == "return" ||
                        op == "bitand" || op == "bitor" || op == "bitxor";
        if (constExpr && domainOp) enumProvenance(constExpr, enumUsr, enumConst);
        llvm::outs() << "{\"t\":\"use\",\"key\":\"" << js(key)
                     << "\",\"op\":\"" << js(op) << "\"";
        if (hasVal) {
            llvm::outs() << ",\"value\":";
            if (isUnsigned) llvm::outs() << (uint64_t)val;
            else llvm::outs() << val;
            llvm::outs() << ",\"value_unsigned\":" << (isUnsigned ? "true" : "false");
        }
        if (hasShift) llvm::outs() << ",\"shift\":" << shift;
        if (!mac.empty()) llvm::outs() << ",\"macro\":\"" << js(mac) << "\"";
        if (!enumUsr.empty()) {
            llvm::outs() << ",\"enum_usr\":\"" << js(enumUsr)
                         << "\",\"enum_const\":\"" << js(enumConst) << "\"";
        }
        if (!file.empty()) {
            llvm::outs() << ",\"file\":\"" << js(file) << "\",\"line\":" << line
                         << ",\"col\":" << col;
        }
        if (!fnStack.empty()) {
            llvm::outs() << ",\"fn\":\"" << js(functionKey(fnStack.back())) << "\"";
        }
        llvm::outs() << "}\n";
    }

    void emitEdge(const std::string &src, const std::string &dst, const std::string &op,
                  SourceLocation loc) {
        if (src.empty() || dst.empty() || src == dst) return;
        llvm::outs() << "{\"t\":\"edge\",\"src\":\"" << js(src)
                     << "\",\"dst\":\"" << js(dst)
                     << "\",\"op\":\"" << js(op)
                     << "\",\"file\":\"" << js(fileForUse(loc))
                     << "\",\"line\":" << lineForUse(loc)
                     << ",\"col\":" << colForUse(loc) << "}\n";
    }

    void emitConstSet(const std::string &usr, const std::string &name,
                      const std::string &qname, const std::string &file, unsigned line,
                      const std::vector<int64_t> &vals) {
        llvm::outs() << "{\"t\":\"constset\",\"usr\":\"" << js(usr)
                     << "\",\"name\":\"" << js(name)
                     << "\",\"qname\":\"" << js(qname)
                     << "\",\"file\":\"" << js(file) << "\",\"line\":" << line
                     << ",\"values\":[";
        for (size_t i = 0; i < vals.size(); ++i) {
            if (i) llvm::outs() << ",";
            llvm::outs() << vals[i];
        }
        llvm::outs() << "]}\n";
    }

    void recordInit(const std::string &key, Expr *Init, SourceLocation loc,
                    const std::string &op) {
        int64_t v; bool u = false;
        if (evalInt(Init, v, u)) {
            emitUse(key, op, true, v, u, loc, Init);
        } else {
            for (auto &s : intRefs(Init)) emitEdge(s, key, op, loc);
        }
    }

    std::vector<std::string> lvalueKeys(Expr *E) const {
        std::vector<std::string> out;
        std::set<std::string> seen;
        Expr *S = strip(E);
        if (!S) return out;
        if (MemberExpr *ME = dyn_cast<MemberExpr>(S)) {
            const ValueDecl *D = ME->getMemberDecl();
            if (D && isa<FieldDecl>(D) && isIntType(D->getType())) {
                std::string k = memberKey(ME);
                if (!k.empty() && seen.insert(k).second) out.push_back(k);
            }
        } else if (DeclRefExpr *DR = dyn_cast<DeclRefExpr>(S)) {
            const ValueDecl *D = DR->getDecl();
            if (D && !isa<EnumConstantDecl>(D) && isIntType(D->getType())) {
                std::string k = declKey(D);
                if (!k.empty() && seen.insert(k).second) out.push_back(k);
            }
        } else if (ArraySubscriptExpr *ASE = dyn_cast<ArraySubscriptExpr>(S)) {
            if (arrayElementIsInt(ASE)) {
                std::string k = arrayElementKey(ASE);
                if (!k.empty() && seen.insert(k).second) out.push_back(k);
            }
        } else if (BinaryOperator *BO = dyn_cast<BinaryOperator>(S)) {
            if (BO->isAssignmentOp())
                for (auto &k : lvalueKeys(BO->getLHS()))
                    if (seen.insert(k).second) out.push_back(k);
        }
        return out;
    }

    std::vector<std::string> intRefs(Expr *E) const {
        std::vector<std::string> out;
        std::set<std::string> seen;
        collectRefs(E, out, seen);
        return out;
    }

    std::vector<std::string> bitOpRefs(Expr *E) const {
        Expr *S = strip(E);
        if (const UnaryOperator *UO = dyn_cast_or_null<UnaryOperator>(S)) {
            if (UO->getOpcode() == UO_Not) S = strip(UO->getSubExpr());
        }
        if (const BinaryOperator *BO = dyn_cast_or_null<BinaryOperator>(S)) {
            if (BO->getOpcode() == BO_Shl) {
                int64_t v; bool u = false;
                if (evalInt(BO->getLHS(), v, u)) return intRefs(BO->getRHS());
            }
        }
        return intRefs(E);
    }

    void collectRefs(const Expr *E, std::vector<std::string> &out,
                     std::set<std::string> &seen) const {
        if (!E) return;
        const Expr *S = strip(const_cast<Expr *>(E));
        if (!S) return;
        if (const MemberExpr *ME = dyn_cast<MemberExpr>(S)) {
            const ValueDecl *D = ME->getMemberDecl();
            if (D && isa<FieldDecl>(D) && isIntType(D->getType())) {
                std::string k = memberKey(const_cast<MemberExpr *>(ME));
                if (!k.empty() && seen.insert(k).second) out.push_back(k);
            }
            return;
        }
        if (const DeclRefExpr *DR = dyn_cast<DeclRefExpr>(S)) {
            const ValueDecl *D = DR->getDecl();
            if (D && !isa<EnumConstantDecl>(D) && isIntType(D->getType())) {
                std::string k = declKey(D);
                if (!k.empty() && seen.insert(k).second) out.push_back(k);
            }
            return;
        }
        if (const ArraySubscriptExpr *ASE = dyn_cast<ArraySubscriptExpr>(S)) {
            if (arrayElementIsInt(const_cast<ArraySubscriptExpr *>(ASE))) {
                std::string k = arrayElementKey(const_cast<ArraySubscriptExpr *>(ASE));
                if (!k.empty() && seen.insert(k).second) out.push_back(k);
            }
            return;
        }
        if (const CallExpr *CE = dyn_cast<CallExpr>(S)) {
            const FunctionDecl *FD = CE->getDirectCallee();
            if (!FD) {
                if (const CXXMemberCallExpr *MCE = dyn_cast<CXXMemberCallExpr>(CE))
                    FD = MCE->getMethodDecl();
            }
            if (FD && isIntType(FD->getReturnType())) {
                const FunctionDecl *Canon = FD->getCanonicalDecl();
                if (Canon && isProject(fileFor(Canon->getLocation()))) {
                    std::string k = functionKey(Canon) + "#ret";
                    if (seen.insert(k).second) out.push_back(k);
                }
            }
            return;
        }
        if (const UnaryOperator *UO = dyn_cast<UnaryOperator>(S)) {
            if (UO->getOpcode() == UO_Not)
                collectRefs(UO->getSubExpr(), out, seen);
            return;
        }
        if (const ConditionalOperator *Cond = dyn_cast<ConditionalOperator>(S)) {
            collectRefs(Cond->getTrueExpr(), out, seen);
            collectRefs(Cond->getFalseExpr(), out, seen);
            return;
        }
    }
};

class ExtractConsumer : public ASTConsumer {
public:
    explicit ExtractConsumer(CompilerInstance &CI) : Visitor(CI) {}
    void HandleTranslationUnit(ASTContext &Ctx) override {
        Visitor.TraverseDecl(Ctx.getTranslationUnitDecl());
        llvm::outs().flush();
    }

private:
    ExtractVisitor Visitor;
};

class ExtractAction : public ASTFrontendAction {
public:
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &CI,
                                                   StringRef) override {
        return std::make_unique<ExtractConsumer>(CI);
    }
};

} // namespace

int main(int argc, char **argv) {
    if (argc < 4) {
        llvm::errs() << "usage: enum_extractor <working-dir> <file> "
                        "[--project-prefix p]... -- <clang args...>\n";
        return 2;
    }
    std::string workDir = argv[1];
    gRootDir = workDir;
    std::string file = argv[2];
    int i = 3;
    while (i < argc && std::string(argv[i]) != "--") {
        std::string a = argv[i];
        if (a == "--project-prefix" && i + 1 < argc) {
            gProjectPrefixes.push_back(argv[++i]);
        }
        ++i;
    }
    if (i < argc && std::string(argv[i]) == "--") ++i;
    if (gProjectPrefixes.empty()) {
        gProjectPrefixes.push_back("src/kyoshin/");
        gProjectPrefixes.push_back("include/kyoshin/");
    }
    std::vector<std::string> args;
    for (; i < argc; ++i) args.push_back(argv[i]);
    auto db = std::make_unique<FixedCompilationDatabase>(workDir, args);
    ClangTool Tool(*db, std::vector<std::string>{file});
    return Tool.run(newFrontendActionFactory<ExtractAction>().get()) ? 1 : 0;
}
