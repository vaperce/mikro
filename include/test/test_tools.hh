#ifndef TEST_TOOLS_HH_
# define TEST_TOOLS_HH_

# define TEST_NAME(name)  dsp::kout << "{'" name "',"
# define TEST_TAB         dsp::kout << "'tests':["
# define TEST_MSG(msg)    dsp::kout << "'msg':'" msg "'},"
# define TEST_TAB_END     dsp::kout << "{'name':'null'}]"
# define TEST_END         dsp::kout << "}"

#endif /* TEST_TOOLS_HH_ */
