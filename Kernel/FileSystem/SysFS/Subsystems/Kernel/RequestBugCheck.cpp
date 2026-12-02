/*
 * Copyright (c) 2023, Liav A. <liavalb@hotmail.co.il>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <Kernel/FileSystem/SysFS/Subsystems/Kernel/RequestBugCheck.h>
#include <Kernel/Library/Panic.h>
#include <Kernel/Tasks/Process.h>

namespace Kernel {

UNMAP_AFTER_INIT NonnullRefPtr<SysFSSystemRequestBugCheck> SysFSSystemRequestBugCheck::must_create(SysFSDirectory const& parent_directory)
{
    return adopt_ref_if_nonnull(new (nothrow) SysFSSystemRequestBugCheck(parent_directory)).release_nonnull();
}

ErrorOr<size_t> SysFSSystemRequestBugCheck::read_bytes(off_t, size_t, UserOrKernelBuffer& buffer, OpenFileDescription*) const
{
    if (Process::current().is_jailed())
        return Error::from_errno(EPERM);
    
    BugCheck(buffer, "User-triggered Bug Check");

    return 0x0;
}

ErrorOr<size_t> SysFSSystemRequestBugCheck::write_bytes(off_t, size_t, UserOrKernelBuffer const&, OpenFileDescription*)
{
    if (Process::current().is_jailed())
        return Error::from_errno(EPERM);

    BugCheck("User-triggered Bug Check");

    return 0x1;
}

ErrorOr<void> SysFSSystemRequestBugCheck::truncate(u64)
{
    return {};
}

}
