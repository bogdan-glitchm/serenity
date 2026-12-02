#pragma once

#include <AK/Types.h>
#include <AK/Format.h>
#include <AK/Function.h>
#include <AK/SinglyLinkedList.h>
#include <AK/Platform.h>
#include <Kernel/Library/KString.h>
#include <Kernel/Locking/Spinlock.h>
#include <AK/Try.h>

namespace Kernel {

class UserOrKernelBuffer;
ErrorOr<void> write_bugcheck_buffer(
    UserOrKernelBuffer& buffer,
    StringView message,
    size_t offset
);

using invariant_t = u64;

namespace Internal::Invariants {
    struct invariant_node {
        invariant_t id;
        AK::Function<void()> verifier;
    };

    extern AK::SinglyLinkedList<invariant_node>* invariant_list;
    extern Spinlock<LockRank::Interrupts> bugcheck_lock;
};


invariant_t add_invariant(AK::Function<void()> verifier);
AK::ErrorOr<Internal::Invariants::invariant_node> rm_invariant(invariant_t invariant);

template<typename... Parameters>
NEVER_INLINE void BugCheck(AK::CheckedFormatString<Parameters...> fmt, Parameters const&... parameters) {
    auto interrupt_state = Internal::Invariants::bugcheck_lock.lock();

    auto current_id = Processor::current_id();

    if (Processor::is_smp_enabled()) {
        Processor::for_each([&](Processor& processor) {
            if (processor.id() == current_id)
                return;

            Processor::smp_unicast(processor.id(), [] {
                auto inner_interrupt_state = Internal::Invariants::bugcheck_lock.lock();
                Internal::Invariants::bugcheck_lock.unlock(inner_interrupt_state);
            }, true);
        });
    }

    dmesgln(fmt.view(), parameters...);

    u64 i = 0;
    for (const auto& invariant : *Internal::Invariants::invariant_list) {
        invariant.verifier();
        dbg("[{}] Passed invariant #{}\r", i, invariant.id);
        i++;
    }
    dbg("\n");

    Internal::Invariants::bugcheck_lock.unlock(interrupt_state);
};

template<typename... Parameters>
NEVER_INLINE void BugCheck(UserOrKernelBuffer& buffer, AK::CheckedFormatString<Parameters...> fmt, Parameters const&... parameters) {
    auto interrupt_state = Internal::Invariants::bugcheck_lock.lock();

    auto current_id = Processor::current_id();

    if (Processor::is_smp_enabled()) {
        Processor::for_each([&](Processor& processor) {
            if (processor.id() == current_id)
                return;

            Processor::smp_unicast(processor.id(), [] {
                auto inner_interrupt_state = Internal::Invariants::bugcheck_lock.lock();
                Internal::Invariants::bugcheck_lock.unlock(inner_interrupt_state);
            }, true);
        });
    }

    dmesgln(fmt.view(), parameters...);

    u64 i = 0;
    size_t offset = 0;
    for (const auto& invariant : *Internal::Invariants::invariant_list) {
        invariant.verifier();
        dbg("[{}] Passed invariant #{}\r", i, invariant.id);
        auto formatted = MUST(Kernel::KString::formatted("[{}] Passed invariant #{}"sv, i, invariant.id));
        MUST(write_bugcheck_buffer(buffer, formatted->view(), offset));
        offset += formatted->length();
        i++;
    }
    dbg("\n");

    Internal::Invariants::bugcheck_lock.unlock(interrupt_state);
};

}