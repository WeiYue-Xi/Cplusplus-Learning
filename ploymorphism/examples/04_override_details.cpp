#include "examples.h"

#include <iostream>
#include <memory>
#include <string>

namespace {

class Document {
public:
    Document() = default;
    Document(const Document&) = default;
    virtual ~Document() = default;

    virtual std::string type() const { return "Document"; }
    virtual Document* clone() const { return new Document(*this); }

    virtual void print(int copies = 1) const {
        std::cout << "  [Document::print] copies=" << copies << '\n';
    }
};

class PdfDocument : public Document {
public:
    using Document::print; // 引入基类同名函数（若下方新增其他重载可避免隐藏）

    std::string type() const override { return "PdfDocument"; }

    // 协变返回：基类返回 Document*，派生类可返回 PdfDocument*
    PdfDocument* clone() const override { return new PdfDocument(*this); }

    // 演示默认参数静态绑定：切勿在实际项目中修改虚函数默认参数
    void print(int copies = 99) const override {
        std::cout << "  [PdfDocument::print] copies=" << copies << '\n';
    }
};

struct HideBase {
    void greet() const { std::cout << "  [HideBase] greet()\n"; }
    virtual void talk(int x) const { std::cout << "  [HideBase] talk(" << x << ")\n"; }
    virtual ~HideBase() = default;
};

struct HideDerived : HideBase {
    // 非 virtual 且/或参数不同：隐藏而非重写
    void greet() const { std::cout << "  [HideDerived] greet()\n"; }
    void talk(double x) const { std::cout << "  [HideDerived] talk(double " << x << ")\n"; }
};

// 派生类重写虚函数时不加 virtual：依然构成重写，且虚属性继续向下传递
struct LayerBase {
    virtual ~LayerBase() = default;
    virtual void run() const { std::cout << "  [LayerBase] run()\n"; }
};

struct LayerMid : LayerBase {
    void run() const { std::cout << "  [LayerMid] run()\n"; } // 不写 virtual 也不写 override，仍为虚函数
};

struct LayerTop : LayerMid {
    void run() const override { std::cout << "  [LayerTop] run()\n"; } // 可继续被重写
};

// 基类有 private 虚函数（NVI 模式）：派生类不可直接调用 Base::step()，但可以重写
class NviTaskBase {
public:
    virtual ~NviTaskBase() = default;

    void execute() const {
        std::cout << "  [NVI] before -> ";
        step(); // 动态绑定到派生类重写的 step()
    }

private:
    virtual void step() const {
        std::cout << "NviTaskBase::step()\n";
    }
};

class CustomNviTask : public NviTaskBase {
private:
    void step() const override {
        // NviTaskBase::step(); // 编译错误：基类 step() 为 private，派生类不可访问
        std::cout << "CustomNviTask::step()\n";
    }
};

// 对比：基类 public 虚函数被派生类重写到 private，通过基类引用仍可调用
struct AccessBase {
    virtual ~AccessBase() = default;
    virtual void check() const { std::cout << "  [AccessBase] check()\n"; }
};

class AccessDerived : public AccessBase {
private:
    void check() const override { std::cout << "  [AccessDerived(private)] check()\n"; }
};

} // namespace

void demo_override_details() {
    std::cout << "\n=== 4. 虚函数重写与覆盖细节 ===\n";

    PdfDocument pdf;
    const Document& doc_ref = pdf;
    std::unique_ptr<Document> cloned(doc_ref.clone());
    std::cout << "  [Covariant clone] type = " << cloned->type() << '\n';

    // 默认参数按静态类型(Document)绑定 copies=1，函数体按动态类型走 PdfDocument::print
    doc_ref.print();
    pdf.print();

    HideDerived hd;
    const HideBase& hb_ref = hd;
    hb_ref.greet();  // 非虚函数，静态绑定到 HideBase::greet
    hb_ref.talk(10); // 参数不同未构成重写，通过基类引用仍调用 HideBase::talk(int)
    hd.talk(3.14);   // 派生类作用域内隐藏了基类的 talk(int)

    LayerMid mid;
    LayerTop top;
    const LayerBase& base_to_mid = mid;
    const LayerBase& base_to_top = top;
    const LayerMid& mid_to_top = top;
    base_to_mid.run(); // 调用 LayerMid::run()
    base_to_top.run(); // 调用 LayerTop::run()
    mid_to_top.run();  // LayerMid::run() 依然保有虚函数属性，动态分派到 LayerTop::run()

    CustomNviTask nvi_task;
    const NviTaskBase& nvi_ref = nvi_task;
    nvi_ref.execute(); // 外部不可调用 nvi_ref.step()，但 execute() 会动态调用 CustomNviTask::step()

    AccessDerived access_derived;
    const AccessBase& access_ref = access_derived;
    access_ref.check(); // 编译期按 AccessBase(public) 检查通过，运行期调用 AccessDerived::check()
}
