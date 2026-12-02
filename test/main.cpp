#ifndef BOOST_TEST_MODULE
#define BOOST_TEST_MODULE VGears
#include <boost/test/unit_test.hpp>
#endif // !BOOST_TEST_MODULE

#include "TestLog.h"

namespace{

    // The code under test logs through the log manager of Ogre, which has to exist before any test runs: a test that is run
    // first (the order can be random) and doesn't ask for it would abort.
    struct LogForAllTheTests{
        LogForAllTheTests(){TestLog::Ensure();}
    };

}

BOOST_GLOBAL_FIXTURE(LogForAllTheTests);
