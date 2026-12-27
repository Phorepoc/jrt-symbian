// Copyright The Phorepoc Authors
// SPDX-License-Identifier: Apache-2.0
// jrtprobe -- RLibrary::Load of a JRT DLL, Lookup(1) = jni_lookup, then jni_lookup(<a JNI function the DLL defines>).
// What a VM does to bind a Java class's natives. Prints "[jrtprobe] ..." and a final PASS/FAIL line.
#include <e32base.h>
#include <e32debug.h>

typedef void (*TFunc)();
typedef TFunc (*TJniLookup)(const char*);

static TBool Probe(const TDesC& aDll, const char* aFn)
    {
    RLibrary lib;
    TInt r = lib.Load(aDll);
    if (r != KErrNone)
        {
        RDebug::Print(_L("[jrtprobe] %S: Load=%d FAIL"), &aDll, r);
        return EFalse;
        }
    TJniLookup lookup = reinterpret_cast<TJniLookup>(lib.Lookup(1));
    TFunc fn = lookup ? lookup(aFn) : NULL;
    TFunc none = lookup ? lookup("Java_no_such_Function") : NULL;
    TPtrC8 name(reinterpret_cast<const TUint8*>(aFn));
    TBuf<160> n;
    n.Copy(name.Left(160));
    // unsigned long is as wide as a pointer on every architecture. The function lies in the same library as jni_lookup: an address
    // cut to 32 bits on the way through the table is far away from it.
    const TUint64 l = (unsigned long)lookup, f = (unsigned long)fn;
    const TBool near = (f > l ? f - l : l - f) < 0x4000000u;
    RDebug::Print(_L("[jrtprobe] %S: Load=0 jni_lookup=0x%x%08x %S=0x%x%08x near %d (unknown name -> 0x%08x)"),
                  &aDll, (TUint)(l >> 32), (TUint)l, &n, (TUint)(f >> 32), (TUint)f, near, (TUint)(unsigned long)none);
    TBool ok = lookup && fn && near && !none;
    lib.Close();
    return ok;
    }

TInt E32Main()
    {
    RDebug::Print(_L("[jrtprobe] start"));
    TBool ok = Probe(_L("javautils.dll"), "Java_com_nokia_mj_impl_properties_common_FreeMemory__1getFreeMemory");
    ok = Probe(_L("eswt.dll"), "Java_org_eclipse_ercp_swt_expanded_internal_OS_Browser_1Back") && ok;
    ok = Probe(_L("javasecurity.dll"), "Java_com_nokia_mj_impl_security_utils_TelUtils__1getNetworkCodes") && ok;
    RDebug::Print(ok ? _L("[jrtprobe] PASS") : _L("[jrtprobe] FAIL"));
    return 0;
    }
