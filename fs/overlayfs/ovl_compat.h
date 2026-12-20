#ifndef __OVL_COMPAT_310_H
#define __OVL_COMPAT_310_H

#include <linux/version.h>
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/namei.h>
#include <linux/atomic.h>

#ifndef OVERLAYFS_SUPER_MAGIC
#define OVERLAYFS_SUPER_MAGIC 0x794c7630
#endif

#ifndef WHITEOUT_DEV
#define WHITEOUT_DEV MKDEV(0, 0)
#endif

#ifndef IS_WHITEOUT
#define IS_WHITEOUT(inode) (S_ISCHR((inode)->i_mode) && (inode)->i_rdev == WHITEOUT_DEV)
#endif

#ifndef d_is_dir
#define d_is_dir(dentry) ((dentry)->d_inode && S_ISDIR((dentry)->d_inode->i_mode))
#endif

#ifndef d_is_reg
#define d_is_reg(dentry) ((dentry)->d_inode && S_ISREG((dentry)->d_inode->i_mode))
#endif

#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE (1 << 0)
#define RENAME_EXCHANGE  (1 << 1)
#define RENAME_WHITEOUT  (1 << 2)
#endif

#ifndef dir_emit
static inline bool ovl_dir_emit(struct dir_context *ctx, const char *name,
                                int namelen, u64 ino, unsigned type)
{
    return ctx->actor(ctx, name, namelen, ctx->pos, ino, type) == 0;
}
#define dir_emit ovl_dir_emit
#endif

static inline int ovl_compat_whiteout(struct inode *dir, struct dentry *dentry)
{
    return vfs_mknod(dir, dentry, S_IFCHR | 0, WHITEOUT_DEV);
}

static atomic_t ovl_ex_seq = ATOMIC_INIT(0);

static inline int ovl_compat_rename(struct inode *olddir, struct dentry *olddentry,
                                    struct inode *newdir, struct dentry *newdentry,
                                    unsigned int flags)
{
    int err;
    struct dentry *old_parent, *new_parent, *tmp, *old_slot, *new_slot;
    char old_name[NAME_MAX + 1], new_name[NAME_MAX + 1], tmp_name[32];
    int old_len, new_len, tmp_len;

    if (!olddentry || !olddentry->d_inode)
        return -ENOENT;

    if (!flags)
        return vfs_rename(olddir, olddentry, newdir, newdentry);

    old_parent = dget(olddentry->d_parent);
    old_len = olddentry->d_name.len;
    if (old_len > NAME_MAX) {
        dput(old_parent);
        return -ENAMETOOLONG;
    }
    memcpy(old_name, olddentry->d_name.name, old_len);
    old_name[old_len] = '\0';

    if (flags == RENAME_WHITEOUT) {
        err = vfs_rename(olddir, olddentry, newdir, newdentry);
        if (!err) {
            struct dentry *wo = lookup_one_len(old_name, old_parent, old_len);
            if (!IS_ERR(wo)) {
                if (!wo->d_inode)
                    err = ovl_compat_whiteout(olddir, wo);
                dput(wo);
            } else {
                err = PTR_ERR(wo);
            }
        }
        dput(old_parent);
        return err;
    }

    if (flags == RENAME_EXCHANGE) {
        if (!newdentry || !newdentry->d_inode) {
            dput(old_parent);
            return -ENOENT;
        }
        new_parent = dget(newdentry->d_parent);
        new_len = newdentry->d_name.len;
        if (new_len > NAME_MAX) {
            dput(new_parent);
            dput(old_parent);
            return -ENAMETOOLONG;
        }
        memcpy(new_name, newdentry->d_name.name, new_len);
        new_name[new_len] = '\0';

        tmp_len = snprintf(tmp_name, sizeof(tmp_name), ".ovl_ex_%u",
                           atomic_inc_return(&ovl_ex_seq));
        tmp = lookup_one_len(tmp_name, old_parent, tmp_len);
        if (IS_ERR(tmp)) {
            err = PTR_ERR(tmp);
            goto out_parents;
        }
        /* Step 1: move olddentry -> old_parent/tmp_name */
        err = vfs_rename(olddir, olddentry, olddir, tmp);
        dput(tmp);
        if (err)
            goto out_parents;

        /* Step 2: move newdentry -> old_parent/old_name */
        old_slot = lookup_one_len(old_name, old_parent, old_len);
        if (IS_ERR(old_slot)) {
            err = PTR_ERR(old_slot);
            goto out_restore_step1;
        }
        err = vfs_rename(newdir, newdentry, olddir, old_slot);
        dput(old_slot);
        if (err)
            goto out_restore_step1;

        /* Step 3: re-lookup moved olddentry at old_parent/tmp_name and move -> new_parent/new_name */
        tmp = lookup_one_len(tmp_name, old_parent, tmp_len);
        if (IS_ERR(tmp)) {
            err = PTR_ERR(tmp);
            goto out_parents;
        }
        if (!tmp->d_inode) {
            dput(tmp);
            err = -ENOENT;
            goto out_parents;
        }
        new_slot = lookup_one_len(new_name, new_parent, new_len);
        if (IS_ERR(new_slot)) {
            err = PTR_ERR(new_slot);
            dput(tmp);
            goto out_parents;
        }
        err = vfs_rename(olddir, tmp, newdir, new_slot);
        dput(new_slot);
        dput(tmp);
        goto out_parents;

out_restore_step1:
        tmp = lookup_one_len(tmp_name, old_parent, tmp_len);
        if (!IS_ERR(tmp) && tmp->d_inode) {
            old_slot = lookup_one_len(old_name, old_parent, old_len);
            if (!IS_ERR(old_slot)) {
                vfs_rename(olddir, tmp, olddir, old_slot);
                dput(old_slot);
            }
        }
        if (!IS_ERR(tmp))
            dput(tmp);
out_parents:
        dput(new_parent);
        dput(old_parent);
        return err;
    }

    dput(old_parent);
    return -EINVAL;
}

#ifndef lockless_dereference
#define lockless_dereference(p) \
({ \
    typeof(p) _________p1 = ACCESS_ONCE(p); \
    smp_read_barrier_depends(); \
    (_________p1); \
})
#endif

static inline int ovl_compat_check_sticky(struct inode *dir, struct inode *inode)
{
    kuid_t fsuid = current_fsuid();

    if (!(dir->i_mode & S_ISVTX))
        return 0;
    if (uid_eq(inode->i_uid, fsuid))
        return 0;
    if (uid_eq(dir->i_uid, fsuid))
        return 0;
    return !inode_owner_or_capable(inode);
}
#define check_sticky ovl_compat_check_sticky

#ifndef __inode_permission
#define __inode_permission(inode, mask) inode_permission((inode), (mask))
#endif
#endif
