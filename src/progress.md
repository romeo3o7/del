## Trash specification

### High priority

- [x] Home trash is '$XDG_DATA_HOME/Trash'
- [x] Fall back to '~/.local/share/Trash' if the variable is unset or empty
- [x] Objects go in 'files/', metadata in 'info/'
- [x] Stored names are unique and nothing is overwritten
- [x] Info file is named 'NAME.trashinfo'
- [x] Info file has '[Trash Info]', 'Path=', 'DeletionDate='
- [x] Info file is created before the move
- [ ] Info file is created with 'O_EXCL'; on 'EEXIST' pick a new name
- [x] Restore uses 'Path=', never the name in 'files/'
- [ ] Report objects in 'files/' that have no info file
- [ ] Never permanently delete as a silent fallback when trashing fails
- [ ] Create the home trash automatically ('files/' and 'info/')
- [ ] Percent-encode and decode 'Path='

### Low priority

- [ ] Reader ignores unknown lines and accepts keys in any order
- [ ] For a repeated key, use the first one (the spec says this too)
- [ ] Reader rejects a 'Path=' containing '..'
- [x] New 'Path=' values are absolute (home trash)
- [x] 'DeletionDate' is local time, 'YYYY-MM-DDThh:mm:ss'
- [x] Keep permissions and timestamps
- [ ] Check permission before trashing
- [ ] Maintain the 'directorysizes' cache
  - percent-encoded names, updated by temp file plus atomic rename
- [ ] md files check should be an attempt to open

## Bugs

### High priority

- [ ] Metadata reader does not verify it opened a regular file
- [ ] Objects inside Trash can be trashed again (self-protection was lost)
  - fix: reject sources inside 'Trash/files' and 'Trash/info'
- [ ] 'deldir' is still recursive, so stack exhaustion is not fixed
  - fix: iterative traversal; account for the directory fd limit
- [x] No 'HOME' validation (check directory and chain with 'openat2')
- [x] 'HOME' / 'XDG_DATA_HOME' accepted relative values (use own resolver, reject)
- [x] Empty argument resolved to the cwd (reject)
- [x] 'processPath' followed symlinks, including in 'HOME' and the data directory (own path parser)
- [x] '-fr' could delete outside 'HOME', or 'HOME' itself (parent must be inside home)
- [x] Paths outside '/home/user' accepted (trailing slash in the prefix check)
- [x] '-r' accepted '.' and '..'
- [x] 'traildash' stack overflow (bounds checks)
- [x] 'pfd' initialised to 0, could close stdin or stale fds
- [x] '-c' followed intermediate symlinks ('RESOLVE_NO_SYMLINKS')
- [x] Removing a symlink to a directory emptied the target ('lstat')
- [x] 'DT_UNKNOWN' made 'deldir' 'unlink()' a directory
- [x] Leftover '.trashinfo' got clobbered (check 'info/' too)
- [x] Partial metadata write counted as success (compare lengths)
- [x] Object stranded if metadata failed (create metadata first)
- [x] Newline in a name restored under a new name (require 'DeletionDate' after it)
- [x] Metadata files are opened without 'O_NOFOLLOW'.

### Low priority

- [ ] One 'read()'/'write()' call is assumed to transfer everything (loop)
- [ ] 'parsemdfile' accepts a relative 'Path='
- [ ] 'parsemdfile' validates too little
- [ ] Newlines and special characters are not URL-encoded
- [ ] 'conf()' swallows the next line if the first character is '\n'
- [ ] '-p' treats invalid input as "no"
- [ ] 'task()' does not handle 'waitpid()' failure or 'EINTR'
- [ ] 'deldir' does not report partial failures
- [~] Fails on cross-filesystem moving
- [x] Suffixes could push names past 'NAME_MAX' (limit 242 / 246 / 256)
- [x] 246-254 char names overflowed with '.id.trashinfo' (compare against size minus suffixes)
- [x] 'basename' rejected long arguments that get trimmed (compare the new name size)
- [x] Prefix 'Trash' objects could not be removed (next char must be '/' or '\0')
- [x] 'sizeof' included the null terminator
- [x] '-fr' had no path processing and a vague prompt
- [x] 'strtok' cut up 'argv' in messages (copy first)
- [x] 'objpath' and other 'snprintf' results unchecked
- [x] 'del -h' failed when 'Trash/files' or 'Trash/info' was missing (help flags run first)
- [x] Trash/meta fds closed too early
- [x] String paths replaced by directory fds ('renameat2', 'openat', 'unlinkat'), saving 100k bytes + 2kns
- [x] 'clrdir' leaked the 'DIR*' on early return
- [x] 'rstObj' accepted malformed input ('mybasename')
- [x] Answering 'n' returned a wrong status (failure reported as 0)
- [x] Second prompt skipped because of leftover '\n' in stdin
- [x] Duplicated status-and-continue code (macro)

---

## todo

- [ ] utilize 'DT_type' before falling back to 'fstatat'
