#include <gtest/gtest.h>
#include "command_processor.hpp"

TEST(CommandTest, PrintsTrades) {
    CommandProcessor processor;
    EXPECT_EQ(processor.process("SELL 1 5 10300"), "");
    EXPECT_EQ(processor.process("BUY 2 3 MARKET"), "TRADE buy=2 sell=1 price=10300 qty=3\n");
}

TEST(CommandTest, RejectsDuplicateIds) {
    CommandProcessor processor;
    processor.process("BUY 1 5 10000");
    EXPECT_EQ(processor.process("BUY 1 5 10000"), "ERROR duplicate id 1\n");
}

TEST(CommandTest, RejectsBadNumbers) {
    CommandProcessor processor;
    EXPECT_EQ(processor.process("BUY 1 0 10000"), "ERROR bad quantity\n");
    EXPECT_EQ(processor.process("BUY 1 -5 10000"), "ERROR bad quantity\n");
    EXPECT_EQ(processor.process("BUY 1 5 10.5"), "ERROR bad price\n");
}

TEST(CommandTest, RejectsUnknownCancel) {
    CommandProcessor processor;
    EXPECT_EQ(processor.process("CANCEL 9"), "ERROR no waiting order 9\n");
}
