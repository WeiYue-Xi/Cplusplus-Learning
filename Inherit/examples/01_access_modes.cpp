#include "examples.h"

#include <iostream>

namespace {

class Base {
public:
    int pub_val = 1;

    int getPriv() const { return priv_val; }

protected:
    int prot_val = 2;

private:
    int priv_val = 3;
};

class PublicDerived : public Base {
public:
    void testAccess() {
        pub_val = 10;   // public -> public
        prot_val = 20;  // protected -> protected
        // priv_val = 30; // 编译错误：基类 private 成员在派生类中不可直接访问
        std::cout << "[public 继承] pub_val=" << pub_val
                  << ", prot_val=" << prot_val
                  << ", priv_val(通过接口)=" << getPriv() << '\n';
    }
};

class ProtectedDerived : protected Base {
public:
    void testAccess() {
        pub_val = 100;  // public -> protected（类内可访问，类外不可访问）
        prot_val = 200; // protected -> protected
        std::cout << "[protected 继承] 类内 pub_val=" << pub_val
                  << ", prot_val=" << prot_val << '\n';
    }
};

class SubOfProtected : public ProtectedDerived {
public:
    void accessParentProtected() const {
        std::cout << "[protected 继承的子类] 仍可访问 pub_val=" << pub_val << '\n';
    }
};

class PrivateDerived : private Base {
public:
    void testAccess() {
        pub_val = 1000;  // public -> private
        prot_val = 2000; // protected -> private
        std::cout << "[private 继承] 类内 pub_val=" << pub_val
                  << ", prot_val=" << prot_val << '\n';
    }
};

// struct 默认 public 继承，class 默认 private 继承
struct StructDerived : Base {
    int sum() const { return pub_val + prot_val; }
};

} // namespace

void demo_inheritance_access() {
    PublicDerived pub;
    pub.testAccess();
    pub.pub_val = 11; // OK：public 继承后仍为 public
    std::cout << "[类外访问 public 继承] pub.pub_val=" << pub.pub_val << '\n';

    ProtectedDerived prot;
    prot.testAccess();
    // prot.pub_val; // 编译错误：protected 继承后在类外不可访问
    SubOfProtected subProt;
    subProt.testAccess();
    subProt.accessParentProtected();

    PrivateDerived priv;
    priv.testAccess();
    // priv.pub_val; // 编译错误：private 继承后在类外不可访问

    StructDerived sd;
    std::cout << "[struct 默认 public 继承] sd.pub_val=" << sd.pub_val
              << ", sum=" << sd.sum() << '\n';
}
