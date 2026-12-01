#ifndef EXPLORER2_WIN10_POLICY_H
#define EXPLORER2_WIN10_POLICY_H
/* Windows 11 shares version 10.0, but starts at build 22000.
   Do not apply client workarounds to Server or other Windows versions. */
static BOOL win10_client_version(unsigned major,unsigned minor,unsigned build,unsigned product_type){
    return major==10&&minor==0&&build>=10240&&build<22000&&product_type==1;
}
#endif
