/* ndk - [ errorCodes.h ]
 *
 * General error codes for ndk kerenl
 *
 * (c)2004 dcipher / neuraldk
 *           www.neuraldk.org
 */

/**
 * @defgroup Error errorCodes.h: Error codes
 * @ingroup core
 *
 * This file defines all the possible error codes returned by kernel
 * functions
 */
/** @{ */

#ifndef __ndk_errorcodes_h__
#define __ndk_errorcodes_h__

/*! All possible error codes returned by ndk functions */
typedef enum _ErrorCode {
   ErrorNoError = 0,
   ErrorNotSupported,
   ErrorNotOwner,
   ErrorResourceBusy,
   ErrorBadParam,
   ErrorNotAvailable,
   ErrorTimedOut,
   ErrorNotFound,
   ErrorOutOfMemory,
   ErrorResourcePreempted,
   ErrorRequestInterruptedByUser,
   ErrorOutOfBounds,
   ErrorNotImplemented,
   ErrorUnknown
} ErrorCode;

#endif

/** @} */
