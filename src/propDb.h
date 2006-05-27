/* ndk - [ propDb.h ]
 *
 * Database of run/build-time property
 *
 * (c)2006 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
* @defgroup PropDb propDb.h: Property Database
* @ingroup core
*
* This file defines an interface for querying build/run-time properties.
* These properties can be stored as either #defines or as an internal
* array.  The defines execute faster while array data can be easily
* changed in a hex editor.
*
*/
/** @{ */

#ifndef __ndk_propdb_h__
#define __ndk_propdb_h__

#include <generated/properties.h>

#if (Property_propdb_method == arrays)

#define propertyGetAsString(x, v) \
   propertyGetStringFromArray(#x, v)

#define propertyGetAsInteger(x, v) \
   propertyGetIntegerFromArray(#x, v)

#else

#define propertyGetAsString(x, v) \
   *v = PropertyQuoted_##x

#define propertyGetAsInteger(x, v) \
   *v = Property_##x

#endif

/** TODO: string length? */
ErrorCode propertyGetStringFromArray(String propName, Pointer value);
ErrorCode propertyGetIntegerFromArray(String propName, Pointer value);

#endif

/** @} */
