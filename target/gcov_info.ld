/* ELF (GNU ld): collects the gcov_info pointers that -fprofile-info-section
 * puts in .gcov_info, between __gcov_info_start and __gcov_info_end.
 * Link with -Wl,-T,gcov_info.ld: INSERT keeps the default script.
 * On a bare-metal target with its own script, add the output section there
 * instead (after .rodata puts it in ROM). */
SECTIONS
{
  .gcov_info :
  {
    PROVIDE (__gcov_info_start = .);
    KEEP (*(.gcov_info))
    PROVIDE (__gcov_info_end = .);
  }
}
INSERT AFTER .data;
