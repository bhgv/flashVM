/* FlashVM: managed object/resource identities shared by runtime and graph transport. */
#ifndef FVM_RESOURCE_KINDS_H
#define FVM_RESOURCE_KINDS_H /* Header guard. */
/* Unmanaged-layout ordinary table/object; no attached resource kind. */
#define FVM_RESOURCE_PLAIN_OBJECT 0
/* Managed identity for channel. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_CHANNEL 1
/* Managed identity for worker. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_WORKER 2
/* Managed identity for gc namespace. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_GC_NAMESPACE 3
/* Managed identity for thread namespace. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_THREAD_NAMESPACE 4
/* Resource ID 5 is reserved for previously encoded channel namespaces. */
/* Managed identity for userdata. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_USERDATA 6
/* Managed identity for mutex. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_MUTEX 8
/* Managed identity for math namespace. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_MATH_NAMESPACE 10
/* Managed identity for boolean. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_BOOLEAN 20
/* Managed identity for boolean class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_BOOLEAN_CLASS 21
/* Managed identity for error. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_ERROR 22
/* Managed identity for error class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_ERROR_CLASS 23
/* Managed identity for number. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_NUMBER 24
/* Managed identity for number class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_NUMBER_CLASS 25
/* Managed identity for string. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_STRING 26
/* Managed identity for string class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_STRING_CLASS 27
/* Managed identity for array. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_ARRAY 28
/* Managed identity for array class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_ARRAY_CLASS 29
/* Managed identity for object. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_OBJECT 30
/* Managed identity for object class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_OBJECT_CLASS 31
/* Managed identity for script function. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_SCRIPT_FUNCTION 32
/* Managed identity for function class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_FUNCTION_CLASS 33
/* Managed identity for date. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_DATE 34
/* Managed identity for date class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_DATE_CLASS 35
/* Managed identity for native function. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_NATIVE_FUNCTION 36
/* Managed identity for super. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_SUPER 37
/* Managed identity for movieclip. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_MOVIECLIP 40
/* Managed identity for movieclip class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_MOVIECLIP_CLASS 41
/* Managed identity for point. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_POINT 42
/* Managed identity for matrix. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_MATRIX 43
/* Managed identity for point class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_POINT_CLASS 44
/* Managed identity for matrix class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_MATRIX_CLASS 45
/* Managed identity for rectangle. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_RECTANGLE 46
/* Managed identity for rectangle class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_RECTANGLE_CLASS 47
/* Managed identity for color transform. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_COLOR_TRANSFORM 48
/* Managed identity for color transform class. Preserve this numeric ID for existing graph
 * transport. */
#define FVM_RESOURCE_COLOR_TRANSFORM_CLASS 49
/* Managed identity for transform. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_TRANSFORM 50
/* Managed identity for transform class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_TRANSFORM_CLASS 51
/* Managed identity for bitmap data. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_BITMAP_DATA 52
/* Managed identity for bitmap data class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_BITMAP_DATA_CLASS 53
/* Managed identity for color matrix filter. Preserve this numeric ID for existing graph transport.
 */
#define FVM_RESOURCE_COLOR_MATRIX_FILTER 54
/* Managed identity for color matrix filter class. Preserve this numeric ID for existing graph
 * transport. */
#define FVM_RESOURCE_COLOR_MATRIX_FILTER_CLASS 55
/* Managed identity for bitmap filter. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_BITMAP_FILTER 56
/* Managed identity for bitmap filter class. Preserve this numeric ID for existing graph transport.
 */
#define FVM_RESOURCE_BITMAP_FILTER_CLASS 57
/* Managed identity for text format. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_TEXT_FORMAT 1001
/* Managed identity for text field. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_TEXT_FIELD 1002
/* Managed identity for text format class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_TEXT_FORMAT_CLASS 1003
/* Managed identity for text field class. Preserve this numeric ID for existing graph transport. */
#define FVM_RESOURCE_TEXT_FIELD_CLASS 1004
/* Stable managed identity for blur filter. */
#define FVM_RESOURCE_BLUR_FILTER 58
/* Stable managed identity for blur filter class. */
#define FVM_RESOURCE_BLUR_FILTER_CLASS 59
/* Stable managed identity for convolution filter. */
#define FVM_RESOURCE_CONVOLUTION_FILTER 60
/* Stable managed identity for convolution filter class. */
#define FVM_RESOURCE_CONVOLUTION_FILTER_CLASS 61
/* Private lexical With node: resource_result retains its object, prototype its parent scope. */
#define FVM_RESOURCE_WITH_SCOPE 38
#define FVM_RESOURCE_VARIABLE_REF 62 /* Private operand retaining an AS storage owner. */
#define FVM_RESOURCE_STYXRPC_INT_REF 64 /* Private issuer identity of an imported Int32 cell. */
#define FVM_RESOURCE_TABLE_INDEX_BINDING 66 /* Private backing object of a live native numeric entry. */
#define FVM_RESOURCE_STYXRPC_CELL_VIEW 67 /* Private view of shared container data. */
#define FVM_RESOURCE_LINKED_SOUND 69 /* Owner-local Sound playback identity and traced clip edges. */
#define FVM_RESOURCE_NET_CONNECTION 70 /* AVM1 NetConnection endpoint and lifecycle state. */
#define FVM_RESOURCE_NET_STREAM 71     /* Owner-local buffered FLV and traced playback edges. */
#define FVM_RESOURCE_NET_REMOTING_BATCH 72 /* Private queued or in-flight AMF0 HTTP response receiver. */
#define FVM_RESOURCE_FILE_REFERENCE 73 /* Nonportable FileReference selection and request state. */
#define FVM_RESOURCE_FILE_REFERENCE_LIST 74 /* Nonportable FileReferenceList chooser state. */
#define FVM_RESOURCE_AVM1_CAMERA 75 /* Owner-local camera stream and retained Video attachments. */
#define FVM_RESOURCE_AVM1_MICROPHONE 76 /* Owner-local microphone controls and host authorization. */
#define FVM_RESOURCE_AVM2_DOMAIN 77 /* Owner-local ABC, native code and traced script state. */
#define FVM_RESOURCE_AVM2_CLASS 78 /* Owner-local authored class value with a managed domain edge. */
#define FVM_RESOURCE_AVM2_BUILTIN_CLASS 79 /* Owner-local built-in AS3 class token. */
#define FVM_RESOURCE_AVM2_FUNCTION 80 /* AVM2 callable retaining its domain and receiver or scopes. */
#define FVM_RESOURCE_AVM2_LOADER_INFO 81 /* Stable managed LoaderInfo and listener table. */
#define FVM_RESOURCE_AVM2_URL_REQUEST 82 /* Managed AS3 URLRequest containing a counted reference. */
#define FVM_RESOURCE_AVM2_LOAD_EVENT 83 /* Managed AS3 event with LoaderInfo target and payload. */
#define FVM_RESOURCE_AVM2_INSTANCE 84 /* Ordinary authored AVM2 object with fixed managed fields. */
#define FVM_RESOURCE_AVM2_ACTIVATION 85 /* Captured AVM2 scope with mutable managed slots. */
#define FVM_RESOURCE_AVM2_ASYNC_TASK 86 /* Script facade for a shared native asynchronous task. */
#define FVM_RESOURCE_AVM2_ASYNC_RESULT 87 /* Immutable view of an AS3 task's status and value. */
#define FVM_RESOURCE_AVM2_REGEXP 88 /* Owner-local compiled pattern with a rooted source and mutable cursor. */
#define FVM_RESOURCE_AVM2_BYTE_ARRAY 89 /* Owner-local binary data with a cursor and byte order. */
#define FVM_RESOURCE_AVM2_GRAPHICS 90 /* AS3 pen retaining its native MovieClip. */
#define FVM_RESOURCE_AVM2_MATRIX 91 /* Typed AS3 affine coefficients in a managed object. */
#define FVM_RESOURCE_AVM2_SCENE 92 /* Readonly AS3 scene descriptor with a label snapshot. */
#define FVM_RESOURCE_AVM2_FRAME_LABEL 93 /* Readonly AS3 frame label and its relative number. */
#define FVM_RESOURCE_AVM2_STAGE 94 /* AS3 view of the host stage and presented root. */
#define FVM_RESOURCE_AVM2_EVENT_DISPATCHER 95 /* AS3 EventDispatcher with local listener state. */
#define FVM_RESOURCE_AVM2_TIMER 96 /* AS3 Timer with an owner-local registration and listeners. */
#define FVM_RESOURCE_AVM2_XML 97 /* AS3 view retaining a shared XML node or attribute text. */
#define FVM_RESOURCE_AVM2_XML_LIST 98 /* Ordered managed XML views. */
#define FVM_RESOURCE_AVM2_WITH_SCOPE 99 /* Private retained dynamic scope of an ABC closure. */
#define FVM_RESOURCE_AVM2_FONT 100 /* AS3 Font retaining an immutable SWF face. */
#define FVM_RESOURCE_AVM2_SLOT_RECORD 101 /* Sealed native AS3 record with GC-traced slots. */
#define FVM_RESOURCE_AVM2_URL_VARIABLES 102 /* Dynamic AS3 form-query properties. */
#define FVM_RESOURCE_AVM2_LIBRARY_VALUE 103 /* Managed native Player 9 library value. */
#define FVM_RESOURCE_AVM2_VECTOR 104 /* Owner-local typed dense Vector with GC-traced elements. */
#define FVM_RESOURCE_AVM2_VECTOR3D 105 /* Typed flash.geom.Vector3D with four numeric slots. */
#define FVM_RESOURCE_AVM2_MATRIX3D 106 /* Typed flash.geom.Matrix3D with native binary32 coefficients. */
#define FVM_RESOURCE_AVM2_PROJECTION 107 /* Numeric standalone flash.geom.PerspectiveProjection. */
#endif
