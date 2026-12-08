"""Check production integration boundaries; not a Windows or 7-Zip runtime test."""
from pathlib import Path
root=Path(__file__).resolve().parent.parent
read=lambda n:(root/n).read_text()
engine=read('src/archive_engine.inc'); pane=read('src/archive_pane.inc'); site=read('src/archive_open.inc'); main=read('src/explorer2.c'); tree=read('src/tree_drop.inc')
assert '7zFM.exe' not in engine+pane+site
assert 'queue_archive(slot,path)' in site and 'archive_default_command' in main
assert 'L"-so"' in engine and 'arc_run(exe,tmp->path,dest,args)' in engine and 'arc_file_size(dest,i->size)' in engine
update=engine[engine.index('static BOOL arc_update('):]
assert update.index('arc_copy_file(archive,copy,0,progress,ARC_STAGE_COPY)') < update.index('arc_run_impl(exe,root,NULL,add,progress,ARC_STAGE_COMPRESS)') < update.index('arc_run_impl(exe,root,NULL,test,progress,ARC_STAGE_VERIFY)') < update.index('arc_list(exe,copy,tmp,result') < update.index('MoveFileExW(copy,archive')
assert 'L"-up1q1r2x1y1z1w1"' in update and 'arc_current_stamp(archive,stamp)' in update and 'if(created_copy)DeleteFileW(copy)' in update
assert 'RegisterDragDrop(v->list' in pane and 'ARC_CF_HDROP' in pane and 'DoDragDrop(data,&src,ARC_COPY' in pane and 'SHCreateDataObject(parent,count' in pane
assert 'r->job.lane=ASYNC_ARCHIVE' in pane and 'archive_ole_drag' in read('src/async_jobs.inc')
assert 'favorite==favorites_root' in tree and 'TVGN_DROPHILITE,(LPARAM)(effect?favorite:NULL)' in tree
assert 'if(target==favorites_root)return TVI_FIRST;' in read('src/favorite_insert.inc')
assert 'FAVORITE_DELETE_LABEL L"&Löschen"' in read('src/favorite_remove.inc')
print('v29 integration: archive routing, staged add/extract, copy-only OLE, worker dispatch, star drop, safe Delete label passed (source checks).')
