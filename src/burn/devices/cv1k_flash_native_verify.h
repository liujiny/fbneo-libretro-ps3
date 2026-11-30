/* Diagnostic-only CellFS/VFS coherence test, outside the benchmark window.
 * It never opens the ROM/flash image for writing. */
static bool cv1k_flash_native_verify()
{
	const char *path="/dev_hdd0/tmp/fbneo-native-read-stage14-selftest.tmp";
	FILE *existing=fopen(path,"rb");
	if(existing) { fclose(existing); return false; }
	FILE *f=fopen(path,"w+b");
	if(!f) return false;
	unsigned char expected[4224],actual[2112];
	for(unsigned i=0;i<sizeof(expected);++i)expected[i]=(unsigned char)(i*37u+(i>>4));
	int fd=-1;
	uint64_t got=0;
	bool ok=fwrite(expected,1,sizeof(expected),f)==sizeof(expected) && fflush(f)==0;
	if(ok)ok=cellFsOpen(path,CELL_FS_O_RDONLY,&fd,NULL,0)==CELL_FS_SUCCEEDED;
	if(ok)ok=cellFsReadWithOffset(fd,1984,actual,sizeof(actual),&got)==CELL_FS_SUCCEEDED
		&& got==sizeof(actual) && memcmp(actual,expected+1984,sizeof(actual))==0;
	for(unsigned i=2000;i<2004;++i)expected[i]^=0xff;
	if(ok)ok=fseek(f,2000,SEEK_SET)==0 && fwrite(expected+2000,1,4,f)==4 && fflush(f)==0;
	if(ok)ok=cellFsReadWithOffset(fd,1984,actual,sizeof(actual),&got)==CELL_FS_SUCCEEDED
		&& got==sizeof(actual) && memcmp(actual,expected+1984,sizeof(actual))==0;
	/* Positioned reads must not change the separate VFS write cursor. */
	if(ok)ok=ftell(f)==2004;
	if(ok)ok=cellFsReadWithOffset(fd,4214,actual,20,&got)==CELL_FS_SUCCEEDED
		&& got==10 && memcmp(actual,expected+4214,10)==0;
	if(fd>=0)cellFsClose(fd);
	fclose(f);
	if(cellFsUnlink(path)!=CELL_FS_SUCCEEDED)ok=false;
	return ok;
}
