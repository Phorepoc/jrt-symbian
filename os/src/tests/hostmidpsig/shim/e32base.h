// Copyright The Phorepoc Authors
// SPDX-License-Identifier: Apache-2.0

// e32base.h -- host stand-in: the few names of the platform that JRT's common headers use
#ifndef E32BASE_H
#define E32BASE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define IMPORT_C
#define EXPORT_C
typedef int TInt;
typedef unsigned int TUint;
typedef int32_t TInt32;
typedef uint32_t TUint32;
typedef void TAny;
class HBufC;
class TDesC16;
typedef TDesC16 TDesC;

#endif // E32BASE_H
