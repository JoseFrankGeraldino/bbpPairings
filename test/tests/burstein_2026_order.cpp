// C.04.4.2 3.2.2 and 4.1 to 4.3 (version applying from 1 February 2026),
// round 5 of 6. 1 and 4 (3 points) have met, 3 (2.5 points) has met both, so
// the three float into the bracket of 2, 6 and 8 (2 points). 7 and 5, the
// players below, have met, so two players float down ([C4], [C5]). Two
// pairings remain, equal on [C6] to [C8]: 4-2 and 3-6 (floaters 1 and 8) or
// 1-2 and 3-6 (floaters 4 and 8). By Index the bracket is 4, 3, 8, 1, 2, 6
// (BSN 1 to 6): with 4-2 the opponent of BSN 1 has BSN 5, with 1-2 it is a
// floater (BSN 0), so 4-2 comes first. Then 1-7 and 5-8. The earlier code
// paired 1-2. Colours: 1 and 7 last differed when 1 had Black (5.2.4); the
// other pairs follow absolute preferences (5.2.2, 5.2.3).
void TEST_FUNCTION(const testing::Context &context)
{
  auto output_filename = STRINGIFY(TEST_ID) ".output";
  testing::run(
    context.exe_path.string()
    + " --burstein "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -p "
    + (context.data_folder_path / output_filename).string());
  testing::assert_file_content_matches(
    context.data_folder_path / output_filename,
    context.data_folder_path / STRINGIFY(TEST_ID) ".output.expected");
}
