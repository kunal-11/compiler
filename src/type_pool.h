// keep this consistant with TypeFormat
typedef enum {
    Type_None,

    Type_NoReturn,
    Type_TypeId,

    Type_CompUndef,
    Type_CompInt,
    Type_CompFloat,

    Type_Void,
    Type_Bool,
    Type_Usize,
    Type_Isize,

    Type_FirstCustom,
} TypeIndex;

typedef struct {
    u32 id;
} TypeId;

#define TYPE_ID(TypeIndex) ((TypeId){.id = (TypeIndex)})

typedef enum {
    TypeFormat_None,

    TypeFormat_NoReturn,
    TypeFormat_TypeId,
    TypeFormat_CompUndef,
    TypeFormat_CompInt,
    TypeFormat_CompFloat,

    TypeFormat_Void,
    TypeFormat_Bool,

    TypeFormat_Usize,
    TypeFormat_Isize,
    // end reserved types

    TypeFormat_FixedInt,
    TypeFormat_Float,

    TypeFormat_Fn,
    TypeFormat_Ptr,
} TypeFormat;

typedef struct {
    bool is_signed;
    u16 width;
} FixedInt;

typedef enum {
    Float_32,
    Float_64,
} FloatFormat;

typedef struct {
    TypeId to;
} PtrInfo;

typedef struct {
    TypeId *args;
    TypeId *rets;
    u32 args_count;
    u32 rets_count;
} FnTypeInfo;

typedef struct {
    TypeFormat format;
    union {
        FixedInt fixed_int;
        FloatFormat float_format;
        PtrInfo ptr_info;
        FnTypeInfo fn;
    };
    TypeId next_in_hash;
} Type;

typedef struct {
    Arena arena;

    GrowList buckets;
    GrowList types;

    u32 bucket_count; // keep pow of 2
    u32 type_count;
} TypePool;

#define TYPE_POOL_LOAD_FACTOR 1.0f

internal TypePool *
type_pool_init(void);

internal Type
type_pool_get_info(TypePool *pool, TypeId id);

internal TypeId
type_pool_get_type_id(TypePool *pool, Type type);
