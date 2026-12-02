#include <Kernel/Library/BugCheck.h>
#include <Kernel/Library/UserOrKernelBuffer.h>

static Kernel::invariant_t last_invariant_id = 1;

namespace Kernel {

ErrorOr<void> write_bugcheck_buffer(
    UserOrKernelBuffer& buffer,
    StringView message,
    size_t offset
) {
    return buffer.write(message.characters_without_null_termination(), offset, message.length());
};

namespace Internal::Invariants {
    AK::SinglyLinkedList<invariant_node>* invariant_list = nullptr;
    Spinlock<LockRank::Interrupts> bugcheck_lock;
}

static void initialize_invariant_list() {
    if (Internal::Invariants::invariant_list)
        return;

    Internal::Invariants::invariant_list = new AK::SinglyLinkedList<Internal::Invariants::invariant_node>();
}

invariant_t add_invariant(AK::Function<void()> verifier) {
    initialize_invariant_list();

    invariant_t new_id = 1;

    if (Internal::Invariants::invariant_list->size() >= 1)
        new_id = last_invariant_id + 1;

    last_invariant_id = new_id;
    
    MUST(Internal::Invariants::invariant_list->try_append(
        Internal::Invariants::invariant_node {
            .id = new_id,
            .verifier = AK::move(verifier)
        }
    ));

    return new_id;
}

AK::ErrorOr<Internal::Invariants::invariant_node> rm_invariant(invariant_t invariant) {
    initialize_invariant_list();

    VERIFY(invariant != 0);

    for (auto it = Internal::Invariants::invariant_list->begin(); it != Internal::Invariants::invariant_list->end(); ++it) {
        if (it->id == invariant) {
            auto data = AK::move(*it);
            Internal::Invariants::invariant_list->remove(it);
            return data;
        }
    }
    dbgln("rm_invariant: No such invariant ID {}", invariant);
    return AK::Error::from_errno(ENOENT);
}

}