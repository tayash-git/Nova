#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalValue.h>
#include <llvm/Support/raw_ostream.h>
#include <memory>
#include <span>
#include <string_view>
#include <vector>
#include <windows.h>
#include <winnt.h>

#include "../include/binary/coff/coff_generator.hpp"
#include "../include/binary/binary_structs.hpp"
#include "../include/containers/arena_container.hpp"

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>

int main() {
    llvm::LLVMContext ctx;
    auto mod = std::make_unique<llvm::Module>("context1", ctx);
    llvm::IRBuilder<> ir_builder(ctx);

    auto* fType = llvm::FunctionType::get(
        ir_builder.getInt32Ty(),
        {ir_builder.getInt32Ty(), ir_builder.getInt32Ty()},
        false
    );

    auto function = llvm::Function::Create(
        fType,
        llvm::GlobalValue::ExternalLinkage,
        "entry",
        mod.get()
    );

    function->getArg(0)->setName("R0");
    function->getArg(1)->setName("R1");

    auto* entry = llvm::BasicBlock::Create(ctx, "entry", function);
    ir_builder.SetInsertPoint(entry);

    auto* sum = ir_builder.CreateAdd(function->getArg(0), function->getArg(1), "sum");
    ir_builder.CreateRet(sum);

    mod->print(llvm::outs(), nullptr);
    return 0;
}
