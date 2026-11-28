/* fsquery.h - IsFileSystem() for a running handler, without waiting forever.
 *
 * The Workbench editors list the devices that IsFileSystem() accepts. IsFileSystem() sends ACTION_IS_FILESYSTEM
 * and waits for the reply; a handler that never answers (V4 24.11: after FTP: was started, the editor hung)
 * blocks the page for good. fsq_ask() sends the same packet itself and waits at most ms milliseconds:
 *   1 = a file system, 0 = not one (or no handler), -1 = no answer in time.
 * fsq_ask_res2() is the same and also gives the reply's dp_Res2 (the IoErr() IsFileSystem() leaves).
 * A packet that got no answer is left allocated with its port (a small leak), so a late reply never lands in freed
 * memory; the port is not used again. Only for handlers that run (dol_Task set): asking a stopped one would start
 * it, which is what can hang. */
#ifndef FSQUERY_H
#define FSQUERY_H
#ifndef AP_NO_GUI
#include <dos/dosextens.h>

static inline int fsq_ask_res2(struct MsgPort *task, int ms, LONG *res2)
{
    struct MsgPort *port;
    struct StandardPacket *sp;
    int i;
    if (!task) return 0;
    if (!(port = CreateMsgPort())) return 0;
    if (!(sp = AllocVec(sizeof(*sp), MEMF_PUBLIC | MEMF_CLEAR))) { DeleteMsgPort(port); return 0; }
    sp->sp_Msg.mn_Node.ln_Name = (char *)&sp->sp_Pkt;
    sp->sp_Msg.mn_ReplyPort = port;
    sp->sp_Pkt.dp_Link = &sp->sp_Msg;
    sp->sp_Pkt.dp_Port = port;
    sp->sp_Pkt.dp_Type = ACTION_IS_FILESYSTEM;
    PutMsg(task, &sp->sp_Msg);
    for (i = 0; i <= ms / 20; i++) {
        if (GetMsg(port)) {
            int r = sp->sp_Pkt.dp_Res1 != 0;
            if (res2) *res2 = sp->sp_Pkt.dp_Res2;
            FreeVec(sp);
            DeleteMsgPort(port);
            return r;
        }
        Delay(1);
    }
    return -1;                               /* sp and port kept: the handler may still reply */
}

static inline int fsq_ask(struct MsgPort *task, int ms)
{
    return fsq_ask_res2(task, ms, NULL);
}
#endif
#endif
