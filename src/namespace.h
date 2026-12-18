typedef struct Name {
    StringId name;
    File *file;
    AstNode *node; // the decl node

    struct Name *next_in_hash;
} Name;

#define NAME_NULL ((Name *)0)

typedef struct {
    Arena arena;

    GrowList buckets;
    u32 bucket_count;

    u32 name_count;
} Namespace;

#define NAMESPACE_LOAD_FACTOR 1.0f

internal Namespace *
namespace_init(void);

internal Name *
namespace_find_name(Namespace *ns, StringId name);

typedef struct {
    bool redeclared;
    Name *old_name;
} NameAddResult;

internal NameAddResult
namespace_add_name(Namespace *ns, File *file, AstNode *node);
