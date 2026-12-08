"""v27's no-rebuild/no-selection contract, retained by the v28 direct insert path."""
from pathlib import Path
p=Path(__file__).resolve().parent.parent
s=(p/'src/tree_drop.inc').read_text(); tree=(p/'src/shared_tree.inc').read_text(); insert=(p/'src/favorite_insert.inc').read_text()
assert 'insert_dropped_favorites(entries,drop_node,drop_insert_after)' in s
assert 'keep_pending_favorite_refresh();tree_viewport_hold=1;' in s
assert 'if(incremental){merge_added_favorites(r->root);r->root=NULL;}' in tree
assert 'tree_sync_posted=0;if(tree_viewport_hold||' in tree
assert 'restore_favorite_viewport(v);tree_syncing=old_sync;' in insert
assert 'TVM_DELETEITEM' not in insert and 'TVM_ENSUREVISIBLE' not in insert
assert 'sync_tree_scroll();if(!incremental)request_tree_sync();' in tree
print('v27 viewport/no-rebuild contract preserved by v28 direct insertion.')
