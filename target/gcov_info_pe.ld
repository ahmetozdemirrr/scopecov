/* PE/COFF (MinGW ld): as gcov_info.ld; the section must start on a section
 * boundary or Windows refuses to load the image. */
SECTIONS
{
  .gcov_info ALIGN(__section_alignment__) :
  {
    PROVIDE (__gcov_info_start = .);
    KEEP (*(.gcov_info))
    PROVIDE (__gcov_info_end = .);
  }
}
INSERT AFTER .rdata;
