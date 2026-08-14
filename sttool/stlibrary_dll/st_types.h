#ifndef ST_TYPES_H
#define ST_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
#define ST_EXTERN_C extern "C"
#else
#define ST_EXTERN_C
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
  #ifdef ST_BUILD_DLL
    #define ST_API ST_EXTERN_C __declspec(dllexport)
  #else
    #define ST_API ST_EXTERN_C __declspec(dllimport)
  #endif
#else
  #if __GNUC__ >= 4
    #define ST_API ST_EXTERN_C __attribute__((visibility("default")))
  #else
    #define ST_API ST_EXTERN_C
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

/* ST TOOL Return / Status Codes */
#define ST_STATUS_SUCCESS         0
#define ST_STATUS_FAIL           -1
#define ST_STATUS_INVALID_PARAM  -2
#define ST_STATUS_DEVICE_IO      -3
#define ST_STATUS_TIMEOUT        -4
#define ST_STATUS_PRETEST_FAIL   -5
#define ST_STATUS_BAD_BLOCK      -6
#define ST_STATUS_ECC_FAIL       -7
#define ST_STATUS_ISP_FAIL       -8

/* SCSI Pass-through Constants */
#define ST_SCSI_CDB_LEN          16
#define ST_SENSE_BUFFER_LEN      32
#define ST_DEFAULT_TIMEOUT_MS    10000

#endif /* ST_TYPES_H */
