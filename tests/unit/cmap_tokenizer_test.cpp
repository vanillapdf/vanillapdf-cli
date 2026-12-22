#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/fonts/cmap_tokenizer.h"

using namespace std::string_view_literals;
using namespace vanillapdf::cli::text;

using Type = CMapToken::Type;

static void expect_token(CMapTokenizer& tokenizer, Type type, std::string_view value) {
    auto token = tokenizer.Next();
    EXPECT_EQ(token.type, type) << value;
    EXPECT_EQ(token.value, value);
}

TEST(CMapTokenizer, RecognizesEveryType) {
    CMapTokenizer tokenizer("/Name -12.5 [<41 4>] def(text)<<>>");

    expect_token(tokenizer, Type::Name, "Name");
    expect_token(tokenizer, Type::Number, "-12.5");
    expect_token(tokenizer, Type::ArrayBegin, "");
    expect_token(tokenizer, Type::String, "A@");
    expect_token(tokenizer, Type::ArrayEnd, "");
    expect_token(tokenizer, Type::Operator, "def");
    expect_token(tokenizer, Type::String, "text");
    expect_token(tokenizer, Type::Operator, "<<");
    expect_token(tokenizer, Type::Operator, ">");
    expect_token(tokenizer, Type::Operator, ">");
    expect_token(tokenizer, Type::End, "");
    expect_token(tokenizer, Type::End, "");
}

TEST(CMapTokenizer, SkipsComments) {
    CMapTokenizer tokenizer("% a comment <41>\r\none%two\nthree% end");
    expect_token(tokenizer, Type::Operator, "one");
    expect_token(tokenizer, Type::Operator, "three");
    expect_token(tokenizer, Type::End, "");
}

TEST(CMapTokenizer, NestsParentheses) {
    CMapTokenizer tokenizer("(a(b)\\)c)d");
    expect_token(tokenizer, Type::String, "a(b)\\)c");
    expect_token(tokenizer, Type::Operator, "d");
}

TEST(CMapTokenizer, EndsUnterminatedStrings) {
    for (auto data : {"("sv, "(a"sv, "(a\\"sv, "((a)"sv}) {
        CMapTokenizer tokenizer(data);
        expect_token(tokenizer, Type::String, "");
        expect_token(tokenizer, Type::End, "");
    }

    CMapTokenizer tokenizer("<41");
    expect_token(tokenizer, Type::String, "A");
    expect_token(tokenizer, Type::End, "");
}
