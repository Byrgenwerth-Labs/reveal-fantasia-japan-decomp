// bone.c -- loads SAF animations and poses skeletons from their keyframes

#include "common.h"

/*
================
KeyChannel_create

Returns an array of empty animation channels or NULL if allocation fails. Each channel starts with an identity transform.
================
*/
KeyChannel *KeyChannel_create(int num_channels)
{
    KeyChannel *p;
    int i;

    p = Z_Alloc(num_channels * sizeof(KeyChannel));
    if (p) {
        memset(p, 0, num_channels * sizeof(KeyChannel));
        for (i = 0; i < num_channels; i++) {
            m4_set_identity(&p[i].initTM);
        }
    }
    return p;
}

/*
================
KeyChannel_close

Frees the array from KeyChannel_create. The keyframes stay in the SAF buffer.
================
*/
void KeyChannel_close(KeyChannel *ch)
{
    KeyChannel_destroy(ch);
    Z_Free(ch);
}

/*
================
KeyChannel_destroy

Detaches the keyframes from one channel without freeing them
================
*/
void KeyChannel_destroy(KeyChannel *ch)
{
    ch->num_keys = 0;
    ch->keys = NULL;
}

/*
================
KeyChannel_GetKey

Returns the last keyframe at or before mSec. For times before the first keyframe, it returns the first one.
An empty channel gives NULL.
================
*/
generic_key_t *KeyChannel_GetKey(KeyChannel *ch, UINT32 mSec)
{
    generic_key_t *key;
    int i;

    for (i = ch->num_keys - 1; i >= 0; i--) {
        key = &ch->keys[i];
        if (mSec >= key->mSec) {
            return key;
        }
    }
    return ch->keys;
}

/*
================
Bone_create

Returns an array of bones or NULL if allocation fails. Each bone starts with an identity transform and no parent or children.
================
*/
Bone *Bone_create(int num_bones)
{
    Bone *p;
    int i;

    p = Z_Alloc(num_bones * sizeof(Bone));
    if (p) {
        memset(p, 0, num_bones * sizeof(Bone));
        for (i = 0; i < num_bones; i++) {
            m4_set_identity(&p[i].cacheTM);
        }
    }
    return p;
}

/*
================
Bone_close

Frees the array from Bone_create and the first bone's channels. Call Bone_destroy on the other bones first if they have channels.
================
*/
void Bone_close(Bone *bp)
{
    Bone_destroy(bp);
    Z_Free(bp);
}

/*
================
Bone_destroy

Frees one bone's animation channels and clears its links to its parent and children
================
*/
void Bone_destroy(Bone *bp)
{
    int i;

    if (bp->channels) {
        for (i = 0; i < bp->numChannels; i++) {
            KeyChannel_destroy(&bp->channels[i]);
        }
        Z_Free(bp->channels);
    }

    bp->numChannels = 0;
    bp->numChildren = 0;
    bp->parent = NULL;
    bp->children = NULL;
    bp->channels = NULL;
}

/*
================
Bone_CalcTM

Poses this bone and its descendants independently of their parents.
At or past the time limit, every bone needs a keyframe in the chosen channel.
================
*/
void Bone_CalcTM(Bone *bp, int chan, UINT32 mSec, UINT32 mSecLimit)
{
    vec4d pos;
    quaternion quat;
    int i;

    if (mSec >= mSecLimit) {
        generic_key_t *key = KeyChannel_GetKey(&bp->channels[chan], mSec);

        V3D_SET(&pos, key->pos.x, key->pos.y, key->pos.z);
        quat = key->quat;
    } else {
        Bone_interpolate(bp, chan, mSec, &pos, &quat);
    }

    quat_to_matrix(&bp->cacheTM, &quat);
    bp->cacheTM.m30 = pos.x;
    bp->cacheTM.m31 = pos.y;
    bp->cacheTM.m32 = pos.z;

    for (i = 0; i < bp->numChildren; i++) {
        Bone_CalcTM(bp->children[i], chan, mSec, mSecLimit);
    }
}

/*
================
Bone_RecursiveCalcTM

Combines each bone's pose with its parent's, starting with parentTM. Pass NULL for a root bone.
At or past the time limit, every bone needs a keyframe in the chosen channel.
================
*/
void Bone_RecursiveCalcTM(Bone *bp, int chan, UINT32 mSec, UINT32 mSecLimit, matrix *parentTM)
{
    vec4d pos;
    quaternion quat;
    int i;

    if (mSec >= mSecLimit) {
        generic_key_t *key = KeyChannel_GetKey(&bp->channels[chan], mSec);

        V3D_SET(&pos, key->pos.x, key->pos.y, key->pos.z);
        quat = key->quat;
    } else {
        Bone_interpolate(bp, chan, mSec, &pos, &quat);
    }

    quat_to_matrix(&bp->cacheTM, &quat);
    bp->cacheTM.m30 = pos.x;
    bp->cacheTM.m31 = pos.y;
    bp->cacheTM.m32 = pos.z;

    if (parentTM) {
        m4_multiply(&bp->cacheTM, &bp->cacheTM, parentTM);
    }

    for (i = 0; i < bp->numChildren; i++) {
        Bone_RecursiveCalcTM(bp->children[i], chan, mSec, mSecLimit, &bp->cacheTM);
    }
}

/*
================
Bone_interpolate

Blends the bone's position and rotation between successive keyframes.
For a channel with keys, mSec must be at or after the first keyframe and before the last.
An empty channel gives a zero position and a zero quaternion.
================
*/
void Bone_interpolate(Bone *bp, int chan, UINT32 mSec, vec4d *pos, quaternion *quat)
{
    generic_key_t *key_start;
    generic_key_t *key_end;

    key_start = KeyChannel_GetKey(&bp->channels[chan], mSec);
    key_end = key_start + 1;

    if (key_start) {
        float t = (float) (mSec - key_start->mSec) / (key_end->mSec - key_start->mSec);
        vec4d dir;

        V3D_SUB(&dir, &key_end->pos, &key_start->pos);
        V3D_SCALE_ADD(pos, &key_start->pos, &dir, t);
        quat_slerp(quat, &key_start->quat, &key_end->quat, t);
    } else {
        V3D_SET(pos, 0.0f, 0.0f, 0.0f);
        quat->x = quat->y = quat->z = quat->w = 0.0f;
    }
}

/*
================
Skeleton_create

Returns an empty skeleton, or NULL if allocation fails
================
*/
Skeleton *Skeleton_create(void)
{
    Skeleton *sp;

    sp = Z_Alloc(sizeof(Skeleton));
    if (sp) {
        memset(sp, 0, sizeof(Skeleton));
    }
    return sp;
}

/*
================
Skeleton_close

Frees a skeleton from Skeleton_create along with its bones and their channels. The caller still owns the SAF buffer.
================
*/
void Skeleton_close(Skeleton *sp)
{
    Skeleton_destroy(sp);
    Z_Free(sp);
}

/*
================
Skeleton_GetChannelFlags

Returns the channel flags or zero for an invalid channel number. Bit 0 makes each bone move with its parent.
================
*/
UINT32 Skeleton_GetChannelFlags(Skeleton *sp, int chan)
{
    if (chan < 0 || chan >= sp->numChannels) {
        return 0;
    } else {
        return sp->channelInfo[chan].flags;
    }
}

/*
================
Skeleton_GetChannelTimeLimit

Returns the channel's duration in milliseconds, or zero if the channel number is out of range
================
*/
UINT32 Skeleton_GetChannelTimeLimit(Skeleton *sp, int chan)
{
    if (chan < 0 || chan >= sp->numChannels) {
        return 0;
    } else {
        return sp->channelInfo[chan].timeSpan;
    }
}

/*
================
Skeleton_GetChannelFrameRate

Returns the channel's frame rate, or zero if the channel number is out of range
================
*/
int Skeleton_GetChannelFrameRate(Skeleton *sp, int chan)
{
    if (chan < 0 || chan >= sp->numChannels) {
        return 0;
    } else {
        return sp->channelInfo[chan].frameRate;
    }
}

/*
================
Skeleton_GetChannelName

Returns a pointer to the name in the SAF buffer, or NULL if the channel number is out of range
================
*/
char *Skeleton_GetChannelName(Skeleton *sp, int chan)
{
    if (chan < 0 || chan >= sp->numChannels) {
        return NULL;
    } else {
        return (char *) sp->channelInfo[chan].name;
    }
}

/*
================
Skeleton_destroy

Frees the bones, their animation channels and the list of roots. The caller still owns the skeleton and the SAF data.
The root count and loaded flag stay unchanged.
================
*/
void Skeleton_destroy(Skeleton *sp)
{
    int i;

    if (sp->bones) {
        for (i = 0; i < sp->numBones; i++) {
            Bone_destroy(&sp->bones[i]);
        }
        Z_Free(sp->bones);
    }
    if (sp->children) {
        Z_Free(sp->children);
        sp->children = NULL;
    }

    sp->numBones = 0;
    sp->bones = NULL;
    sp->numChannels = 0;
    sp->channelInfo = NULL;
}

/*
================
Skeleton_CalcBoneTransforms

Poses the skeleton at mSec in the chosen animation. The channel number must be valid for every bone.
The channel flags determine whether each bone follows its parent or moves independently.
================
*/
void Skeleton_CalcBoneTransforms(Skeleton *sp, int chan, UINT32 mSec)
{
    UINT32 timeLimit = Skeleton_GetChannelTimeLimit(sp, chan);
    int i;

    if (Skeleton_GetChannelFlags(sp, chan) & 0x1) {
        for (i = 0; i < sp->numChildren; i++) {
            Bone_RecursiveCalcTM(sp->children[i], chan, mSec, timeLimit, NULL);
        }
    } else {
        for (i = 0; i < sp->numChildren; i++) {
            Bone_CalcTM(sp->children[i], chan, mSec, timeLimit);
        }
    }
}

/*
================
Skeleton_GetInitialPosition

Returns a pointer to the first root bone's position at time zero, or NULL if the channel has no keys.
Read only x, y and z. The fourth component holds the keyframe time.
================
*/
vec4d *Skeleton_GetInitialPosition(Skeleton *sp, int chan)
{
    return (vec4d *) KeyChannel_GetKey(&sp->children[0]->channels[chan], 0);
}

/*
================
Skeleton_LoadSAF

Loads the skeleton and returns the SAF buffer. The skeleton uses the channel table, child lists and keyframes in that buffer.
Call Z_Free on the buffer after destroying the skeleton.
================
*/
void *Skeleton_LoadSAF(Skeleton *sp, cdDesc *file)
{
    int i;
    int j;
    int idx;
    matrix t;
    void *p;
    void *data;

    data = FS_load_zfile(file, NULL);

    // Swap the Y and Z axes of each channel's initial transform.
    m4_set_identity(&t);
    t.m11 = t.m22 = 0.0f;
    t.m12 = t.m21 = 1.0f;

    sp->numChannels = ((saf_hdr_t *) data)->channel_count;
    sp->channelInfo = (ChannelInfo *) ((saf_hdr_t *) data + 1);

    sp->numBones = ((saf_hdr_t *) data)->bone_count;
    sp->bones = Bone_create(sp->numBones);

    sp->numChildren = 0;
    p = sp->channelInfo + sp->numChannels;

    for (i = 0; i < sp->numBones; i++) {
        Bone *bone = &sp->bones[i];

        bone->numChildren = ((bone_hdr_t *) p)->child_count;

        if (((bone_hdr_t *) p)->parent_index >= 0 && ((bone_hdr_t *) p)->parent_index < sp->numBones) {
            bone->parent = &sp->bones[((bone_hdr_t *) p)->parent_index];
        } else {
            bone->parent = NULL;
            sp->numChildren++;
        }

        if (bone->numChildren > 0) {
            bone->children = (Bone **) ((bone_hdr_t *) p + 1);
        }

        // The first channel starts on a 16-byte boundary after the child indices.
        p += (sizeof(bone_hdr_t) + bone->numChildren * sizeof(INT32) + 15) & ~15;

        // Replace the child indices in the SAF buffer with pointers to the bones.
        for (j = 0; j < bone->numChildren; j++) {
            bone->children[j] = &sp->bones[(int) bone->children[j]];
        }

        bone->channels = KeyChannel_create(sp->numChannels);
        bone->numChannels = sp->numChannels;

        for (j = 0; j < sp->numChannels; j++) {
            KeyChannel *chan = &bone->channels[j];
            channel_hdr_t *q = p;

            memcpy(&chan->initTM, q->base_tm, sizeof(matrix));
            m4_multiply(&chan->initTM, &t, &chan->initTM);

            if ((chan->num_keys = q->key_count) > 0) {
                chan->keys = (generic_key_t *) (q + 1);
            }

            // Even an empty channel has a header.
            p = (generic_key_t *) (q + 1) + q->key_count;
        }
    }

    sp->children = Z_Alloc(sp->numChildren * sizeof(Bone *));

    for (idx = 0, i = 0; i < sp->numBones; i++) {
        Bone *bone = &sp->bones[i];

        if (!bone->parent) {
            sp->children[idx] = bone;
            idx++;
        }
    }

    sp->isLoaded = 1;
    return data;
}
