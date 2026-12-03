/* Copyright (c) 2026 bhgv
 * EN: Public libgit2 1.x ABI used by hosted Linux Git volumes.
 * RU: Публичный ABI libgit2 1.x, используемый томами Git в Linux.
 */
#ifndef DVM_VOLUME_GIT_API_H
#define DVM_VOLUME_GIT_API_H
#include <stddef.h>
#include <stdint.h>

typedef struct git_repository git_repository;
typedef struct git_object git_object;
typedef struct git_tree git_tree;
typedef struct git_tree_entry git_tree_entry;
typedef struct git_odb git_odb;
typedef struct git_blob git_blob;
typedef struct git_oid git_oid;
typedef int GitWalk(const char *, const git_tree_entry *, void *);

#define DVM_GIT_FUNCTIONS(X) \
    X(int, git_libgit2_init, (void)) \
    X(int, git_libgit2_shutdown, (void)) \
    X(int, git_repository_open_ext, (git_repository **, const char *, unsigned, const char *)) \
    X(void, git_repository_free, (git_repository *)) \
    X(int, git_repository_odb, (git_odb **, git_repository *)) \
    X(void, git_odb_free, (git_odb *)) \
    X(int, git_odb_read_header, (size_t *, int *, git_odb *, const git_oid *)) \
    X(int, git_revparse_single, (git_object **, git_repository *, const char *)) \
    X(int, git_object_peel, (git_object **, const git_object *, int)) \
    X(void, git_object_free, (git_object *)) \
    X(int, git_tree_walk, (const git_tree *, int, GitWalk *, void *)) \
    X(const char *, git_tree_entry_name, (const git_tree_entry *)) \
    X(const git_oid *, git_tree_entry_id, (const git_tree_entry *)) \
    X(int, git_tree_entry_filemode, (const git_tree_entry *)) \
    X(int, git_tree_entry_bypath, (git_tree_entry **, const git_tree *, const char *)) \
    X(int, git_tree_entry_to_object, (git_object **, git_repository *, const git_tree_entry *)) \
    X(void, git_tree_entry_free, (git_tree_entry *)) \
    X(uint64_t, git_blob_rawsize, (const git_blob *)) \
    X(const void *, git_blob_rawcontent, (const git_blob *))

typedef struct GitApi
{
#define DVM_GIT_FIELD(result, name, args) result (*name) args;
    DVM_GIT_FUNCTIONS(DVM_GIT_FIELD)
#undef DVM_GIT_FIELD
} GitApi;

#endif
