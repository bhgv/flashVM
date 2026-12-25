/* Copyright (c) 2026 bhgv
 * EN: ABC 46.16 identifiers shared by the structural reader and runtime linker.
 * RU: Идентификаторы ABC 46.16 для структурного чтения и связывания.
 */
#ifndef FVM_AVM2_ABC_IDS_H
#define FVM_AVM2_ABC_IDS_H

#define FVM_ABC_UTF8 0x01U           /* Strings pool default value. */
#define FVM_ABC_INTEGER 0x03U        /* Signed constant pool default. */
#define FVM_ABC_UINTEGER 0x04U       /* Unsigned constant pool default. */
#define FVM_ABC_PRIVATE_NS 0x05U     /* Distinct namespace per ABC pool entry. */
#define FVM_ABC_DOUBLE 0x06U         /* Double constant pool default. */
#define FVM_ABC_QNAME 0x07U          /* Static namespace and local name. */
#define FVM_ABC_NAMESPACE 0x08U      /* Explicit namespace, also used for unqualified public names. */
#define FVM_ABC_MULTINAME 0x09U      /* Static name in a namespace set. */
#define FVM_ABC_FALSE 0x0aU          /* Boolean false option. */
#define FVM_ABC_TRUE 0x0bU           /* Boolean true option. */
#define FVM_ABC_NULL 0x0cU           /* Null option. */
#define FVM_ABC_QNAME_A 0x0dU        /* QName with attribute lookup. */
#define FVM_ABC_MULTINAME_A 0x0eU    /* Multiname with attribute lookup. */
#define FVM_ABC_RTQNAME 0x0fU        /* Runtime namespace and static name. */
#define FVM_ABC_RTQNAME_A 0x10U      /* RTQName with attribute lookup. */
#define FVM_ABC_RTQNAME_L 0x11U      /* Runtime namespace and runtime name. */
#define FVM_ABC_RTQNAME_LA 0x12U     /* RTQNameL with attribute lookup. */
#define FVM_ABC_PACKAGE_NS 0x16U     /* Namespace of a package's public names. */
#define FVM_ABC_PACKAGE_INTERNAL 0x17U /* Package-internal names. */
#define FVM_ABC_PROTECTED_NS 0x18U   /* Instance protected names. */
#define FVM_ABC_EXPLICIT_NS 0x19U    /* Explicit namespace. */
#define FVM_ABC_STATIC_PROTECTED_NS 0x1aU /* Static protected names. */
#define FVM_ABC_MULTINAME_L 0x1bU    /* Known namespace set and runtime name. */
#define FVM_ABC_MULTINAME_LA 0x1cU   /* MultinameL with attribute lookup. */
#define FVM_ABC_TYPE_NAME 0x1dU      /* Type applied to type arguments. */
#define FVM_ABC_TYPE_ARGUMENT_COUNT 1U /* One type argument in the AVM2 46.16 profile. */
#define FVM_ABC_UNDEFINED 0x00U      /* Undefined option. */

#define FVM_ABC_TRAIT_SLOT 0U        /* Mutable fixed slot. */
#define FVM_ABC_TRAIT_METHOD 1U      /* Declared method. */
#define FVM_ABC_TRAIT_GETTER 2U      /* Getter accessor. */
#define FVM_ABC_TRAIT_SETTER 3U      /* Setter accessor. */
#define FVM_ABC_TRAIT_CLASS 4U       /* Slot containing a class. */
#define FVM_ABC_TRAIT_FUNCTION 5U    /* Slot containing a function. */
#define FVM_ABC_TRAIT_CONST 6U       /* Read-only fixed slot. */
#define FVM_ABC_TRAIT_KIND_MASK 0x0fU /* Low nibble holding the trait kind. */
#define FVM_ABC_TRAIT_FINAL 0x10U    /* This declared method cannot be overridden. */
#define FVM_ABC_TRAIT_OVERRIDE 0x20U /* Override an inherited declared method or accessor. */
#define FVM_ABC_TRAIT_METADATA 0x40U /* A metadata index list follows the trait. */
#define FVM_ABC_FLEX_SCOPE_PADDING 2U /* Flex counts receiver and activation in some recorded outer depths. */
#define FVM_ABC_METHOD_ARGUMENTS 0x01U /* Capture the actual argument list and callee. */
#define FVM_ABC_METHOD_ACTIVATION 0x02U /* This body may create an activation object. */
#define FVM_ABC_METHOD_REST 0x04U     /* Capture surplus arguments in the next local. */
#define FVM_ABC_METHOD_ARG_LOCAL (FVM_ABC_METHOD_ARGUMENTS | FVM_ABC_METHOD_REST) /* One extra register. */
#define FVM_ABC_METHOD_OPTIONAL 0x08U /* The signature supplies trailing defaults. */
#define FVM_ABC_METHOD_DXNS 0x40U /* This body may set its default XML namespace. */
#define FVM_ABC_METHOD_NAMES 0x80U   /* Debug parameter names follow the signature. */
#define FVM_ABC_DEBUG_LOCAL 1U       /* A debug record describes a local register. */
#define FVM_ABC_DEBUG_REF_LOCAL 0x465652U /* Debug extra marks a compiler-managed Ref register. */
#define FVM_ABC_DEBUG_LOCAL_LIMIT 257U /* One receiver slot and 256 encodable locals. */

#define FVM_ABC_INSTANCE_SEALED 0x01U    /* Instances prohibit dynamic additions. */
#define FVM_ABC_INSTANCE_FINAL 0x02U     /* No further subclass is allowed. */
#define FVM_ABC_INSTANCE_INTERFACE 0x04U /* Declares an interface rather than a class. */
#define FVM_ABC_INSTANCE_PROTECTED 0x08U /* A protected namespace index follows. */
#define FVM_AVM2_CLASS_SCOPES 32U /* Maximum captured scope depth of a class. */
#define FVM_AVM2_CLASS_DEPTH 32U /* Maximum verified authored class chain. */
#define FVM_AVM2_SLOT_ID_MAX 0x3fffffffUL /* Maximum slot identifier in a U30 operand. */
#define FVM_AVM2_NO_CLASS ((size_t)-1) /* This declaration or receiver has no authored class. */
#define FVM_AVM2_NO_SLOT ((size_t)-1) /* No matching slot in the lexical script. */
#define FVM_AVM2_CLASS_INDEX_SLOT 0U /* Private class value's numeric index in the domain. */
#define FVM_AVM2_CLASS_FIELD_BASE 1U /* First stored field key on a class object. */
#define FVM_AVM2_CLASS_BASE_TOKEN_SLOT 0x80000000UL /* Immediate runtime base of an authored class token. */
#define FVM_AVM2_CLASS_CAPTURE_COUNT_SLOT 0x80000001UL /* Number of outer scopes on a secondary class token. */
#define FVM_AVM2_CLASS_CAPTURE_FIRST_SLOT 0x80000002UL /* First outer scope entry on a secondary class token. */
#define FVM_AVM2_NO_ENTRY ((size_t)-1) /* A method or binding has no script owner. */
#define FVM_AVM2_NO_METHOD ((size_t)-1) /* This function has no enclosing method. */

#define FVM_ABC_U32_FINAL_MASK 15U /* High four bits of a variable-width U32 operand. */
#define FVM_ABC_SHORT_VALUE_MASK 0xffffUL /* Low 16 bits of pushshort's operand. */
#define FVM_ABC_SHORT_SIGN_BIT 0x8000UL /* Signed 16-bit field's sign bit. */
#define FVM_ABC_SHORT_MODULUS 65536L /* Width of that field for sign extension. */

#define FVM_AVM2_VECTOR_INDEX_ERROR 1125 /* Index outside the permitted Vector range. */
#define FVM_AVM2_VECTOR_FIXED_ERROR 1126 /* A length operation on a fixed Vector. */
#define FVM_AVM2_APPLY_NONGENERIC_ERROR 1127 /* Type application on a nongeneric target. */
#define FVM_AVM2_TYPE_ARGUMENT_COUNT_ERROR 1128 /* Wrong number of generic arguments. */
#define FVM_AVM2_CORRUPT_ABC_ERROR 1107 /* Invalid runtime generic argument. */
#define FVM_AVM2_ARGUMENT_COUNT_ERROR 1063 /* Actual count differs from the method signature. */
#define FVM_AVM2_NONCONSTRUCTIBLE_CLASS_ERROR 2012 /* Native class has no public construction path. */
#define FVM_AVM2_MATH_CONSTRUCTOR_ERROR 1076 /* Math cannot be constructed. */
#define FVM_AVM2_CLASS_CONSTRUCTOR_ERROR 1115 /* Class values are created by loaded definitions. */
#define FVM_AVM2_APPLY_ARRAY_ERROR 1116 /* Function.apply received a non-Array argument list. */
#define FVM_AVM2_ARRAY_LENGTH_ERROR 1005 /* Invalid numeric Array constructor length. */
#define FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR 1001 /* The selected interface initializer has no body. */
#define FVM_AVM2_NONCALLABLE_ERROR 1006 /* The selected value is not callable. */
#define FVM_AVM2_NOT_A_CONSTRUCTOR_ERROR 1007 /* The selected value cannot be constructed. */
#define FVM_AVM2_BOUND_CONSTRUCTOR_ERROR 1064 /* A bound method was used as a constructor. */
#define FVM_AVM2_AMBIGUOUS_BINDING_ERROR 1008 /* More than one trait matches the same name. */
#define FVM_AVM2_XML_FILTER_TYPE_ERROR 1123 /* E4X filter requires XML or XMLList. */
#define FVM_AVM2_CLASS_COERCION_ARITY_ERROR 1112 /* Class conversion expects one value. */
#define FVM_AVM2_COERCION_ERROR 1034 /* A value fails conversion to the required class. */
#define FVM_AVM2_INSTANCEOF_ERROR 1040 /* Right operand of instanceof is not a class or function. */
#define FVM_AVM2_TYPE_OPERAND_ERROR 1041 /* Right operand of is/as is an object without a class. */
#define FVM_AVM2_ARRAY_BOUND_CALLBACK_ERROR 1510 /* A bound Array callback received a separate thisObject. */
#define FVM_AVM2_PRIMITIVE_ERROR 1050 /* Both conversion methods returned objects. */
#define FVM_AVM2_UNDEFINED_PROPERTY_ERROR 1010 /* Object operation on an undefined receiver. */
#define FVM_AVM2_DEFINITION_MISSING_ERROR 1065 /* Strict lexical lookup found no definition. */
#define FVM_AVM2_NULL_PROPERTY_ERROR 1009 /* Property operation without an object receiver. */
#define FVM_AVM2_SEALED_WRITE_ERROR 1056  /* Creation of a property on a sealed instance. */
#define FVM_AVM2_SEALED_READ_ERROR 1069   /* Missing property on a sealed instance. */
#define FVM_AVM2_SUPER_CALL_MISSING_ERROR 1070 /* A base class does not declare the called property. */
#define FVM_AVM2_READ_ONLY_ERROR 1074     /* Assignment to a read-only property. */
#define FVM_AVM2_LOADER_INFO_DISPATCH_ERROR 2118 /* Only the loader may dispatch on LoaderInfo. */
#define FVM_AVM2_GRAPHICS_COORDINATE_ERROR 2004 /* Graphics geometry outside engine bounds. */
#define FVM_AVM2_SCALE_GRID_ARGUMENT_ERROR 2004 /* Invalid coordinates for DisplayObject.scale9Grid. */
#define FVM_AVM2_SPATIAL_MATRIX_ERROR 2004 /* EN: Invalid spatial transform. / RU: Неверное пространственное преобразование. */
#define FVM_AVM2_MATRIX3D_OWNER_ERROR 2189 /* EN: Matrix3D already attached to another DisplayObject. / RU: Matrix3D уже принадлежит другому DisplayObject. */
#define FVM_AVM2_DISPLAY_CHILD_BOUNDS 2006 /* Child index outside its current range. */
#define FVM_AVM2_TEXT_LINE_BOUNDS 2006 /* TextField line index outside its visual layout. */
#define FVM_AVM2_VIDEO_DIMENSION_RANGE 2006 /* Video dimensions outside the Player 9 domain. */
#define FVM_AVM2_NUMBER_RADIX_ERROR 1003 /* Number.toString radix outside 2 through 36. */
#define FVM_AVM2_DISPLAY_NULL_ARGUMENT 2007 /* Required display-list operand is null. */
#define FVM_AVM2_BLEND_MODE_ERROR 2008       /* Unrecognized DisplayObject.blendMode value. */
#define FVM_AVM2_DISPLAY_CYCLE 2024 /* Inserting a parent into its own descendants. */
#define FVM_AVM2_DISPLAY_NOT_CHILD 2025 /* Object is not directly owned by the container. */
#define FVM_AVM2_DISPLAY_LOADER_MUTATION 2069 /* The Loader class owns its content list. */
#define FVM_AVM2_DISPLAY_STAGE_UNIMPLEMENTED 2071 /* Stage does not implement this inherited member. */
#define FVM_AVM2_FRAME_NOT_FOUND 2109 /* Unknown frame label, number or scene. */
#define FVM_AVM2_EVENT_AT_TARGET 2U /* EventPhase.AT_TARGET. */
#define FVM_AVM2_EVENT_CAPTURE 1U /* EventPhase.CAPTURING_PHASE. */
#define FVM_AVM2_EVENT_BUBBLE 3U /* EventPhase.BUBBLING_PHASE. */
#define FVM_AVM2_DISPLAY_PERCENT 100.0 /* Native scale and alpha storage uses percent. */
#define FVM_AVM2_WRITE_ONLY_ERROR 1077    /* Read from a write-only property. */

#endif
