// C.04.4.2 2.2.1 [C4] and 2.3.1 [C5] (version applying from 1 February 2026),
// round 4 of 5 (the seeding rounds are 1 and 2). Player 1 (3 points) has met
// 2 and 4, so the bracket {1, 2, 4} (1 floats in) has at most one pair: 2-4,
// with 1 floating. In the next bracket 1 has met 3, so both float; the last
// bracket pairs 1-6 and 3-5 (5-6 and 3-6 have met). The earlier code paired
// 2 with 3 from the scoregroup below, so the bracket {1, 2, 4} had no pair.
// Colours: 2 and 4 both have a strong preference for White and the same
// colour history, so the higher ranked 4 gets it (5.2.5); 6 has an absolute
// preference for Black (5.2.3); 3 and 5 get their preferences (5.2.2).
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
