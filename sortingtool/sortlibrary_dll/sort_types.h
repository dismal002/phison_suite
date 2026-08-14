#ifndef SORT_TYPES_H
#define SORT_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
#define SORT_EXTERN_C extern "C"
#else
#define SORT_EXTERN_C
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
  #ifdef SORT_BUILD_DLL
    #define SORT_API SORT_EXTERN_C __declspec(dllexport)
  #else
    #define SORT_API SORT_EXTERN_C __declspec(dllimport)
  #endif
#else
  #if __GNUC__ >= 4
    #define SORT_API SORT_EXTERN_C __attribute__((visibility("default")))
  #else
    #define SORT_API SORT_EXTERN_C
  #endif
#endif

/* Win32 Type Aliases for Linux / POSIX compatibility */
#ifndef BYTE
typedef uint8_t BYTE;
#endif

#ifndef WORD
typedef uint16_t WORD;
#endif

#ifndef DWORD
typedef uint32_t DWORD;
#endif

#ifndef BOOL
typedef int BOOL;
#endif

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef HANDLE
typedef void* HANDLE;
#endif

#ifndef UINT
typedef unsigned int UINT;
#endif

#ifndef USHORT
typedef unsigned short USHORT;
#endif

#ifndef ULONG
typedef unsigned long ULONG;
#endif

#ifndef LPCSTR
typedef const char* LPCSTR;
#endif

#ifndef LPSTR
typedef char* LPSTR;
#endif

#ifndef PBYTE
typedef uint8_t* PBYTE;
#endif

#ifndef PDWORD
typedef uint32_t* PDWORD;
#endif

/* SORTING TOOL Return / Status Codes */
#define SORT_STATUS_SUCCESS         0
#define SORT_STATUS_FAIL           -1
#define SORT_STATUS_INVALID_PARAM  -2
#define SORT_STATUS_DEVICE_IO      -3
#define SORT_STATUS_TIMEOUT        -4
#define SORT_STATUS_PRETEST_FAIL   -5
#define SORT_STATUS_BAD_BLOCK      -6
#define SORT_STATUS_ECC_FAIL       -7
#define SORT_STATUS_ISP_FAIL       -8

/* SCSI Pass-through Constants */
#define SORT_SCSI_CDB_LEN          16
#define SORT_SENSE_BUFFER_LEN      32
#define SORT_DEFAULT_TIMEOUT_MS    10000

#endif /* SORT_TYPES_H */
