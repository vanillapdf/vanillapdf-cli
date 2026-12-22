#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "text/fonts/cmap_parser.h"
#include "text/fonts/cmap_tokenizer_base.h"

using namespace vanillapdf::cli::text;

using Type = CMapToken::Type;

// Provides the given tokens, so that the parser is tested without the tokenizer
class FakeTokenizer : public CMapTokenizerBase {
public:
    explicit FakeTokenizer(const std::vector<CMapToken>& tokens) : m_tokens(tokens) {
    }

    CMapToken Next() override {
        if (m_tokens.size() <= m_position) {
            return CMapToken();
        }

        m_position += 1;
        return m_tokens[m_position - 1];
    }

private:
    std::vector<CMapToken> m_tokens;
    std::size_t m_position = 0;
};

static CMapToken make_token(Type type, const std::string& value) {
    CMapToken token;
    token.type = type;
    token.value = value;
    return token;
}

static CMap parse(const std::vector<CMapToken>& tokens) {
    FakeTokenizer tokenizer(tokens);
    CMapParser parser(tokenizer);
    return parser.Parse();
}

TEST(CMapParser, ReadsUnicodeCharacters) {
    auto cmap = parse({
        make_token(Type::Operator, "beginbfchar"),
        make_token(Type::String, "\x01"), make_token(Type::String, "A"),
        make_token(Type::String, "\x02"), make_token(Type::Name, "eacute"),
        make_token(Type::Operator, "endbfchar"),
    });

    EXPECT_EQ(cmap.FindUnicode(1), U"A");
    EXPECT_EQ(cmap.FindUnicode(2), U"\u00E9");
}

TEST(CMapParser, SkipsCodesThatAreTooLong) {
    auto cmap = parse({
        make_token(Type::Operator, "beginbfchar"),
        make_token(Type::String, "12345"), make_token(Type::String, "X"),
        make_token(Type::String, ""), make_token(Type::String, "Y"),
        make_token(Type::String, "\x01"), make_token(Type::String, "A"),
    });

    EXPECT_EQ(cmap.FindUnicode(0), std::nullopt);
    EXPECT_EQ(cmap.FindUnicode(1), U"A");
}

// The array of an invalid range has to be skipped, and not taken for the next one
TEST(CMapParser, SkipsInvalidRanges) {
    auto cmap = parse({
        make_token(Type::Operator, "beginbfrange"),
        make_token(Type::String, "12345"), make_token(Type::String, "12346"),
        make_token(Type::ArrayBegin, ""), make_token(Type::String, "X"), make_token(Type::ArrayEnd, ""),
        make_token(Type::String, "\x01"), make_token(Type::String, "\x02"), make_token(Type::String, "A"),
    });

    EXPECT_EQ(cmap.FindUnicode(0), std::nullopt);
    EXPECT_EQ(cmap.FindUnicode(1), U"A");
    EXPECT_EQ(cmap.FindUnicode(2), U"B");
}

TEST(CMapParser, IgnoresTextsBeyondTheRange) {
    auto cmap = parse({
        make_token(Type::Operator, "beginbfrange"),
        make_token(Type::String, "\xFF\xFF\xFF\xFF"), make_token(Type::String, "\xFF\xFF\xFF\xFF"),
        make_token(Type::ArrayBegin, ""), make_token(Type::String, "A"), make_token(Type::String, "B"),
        make_token(Type::ArrayEnd, ""),
    });

    EXPECT_EQ(cmap.FindUnicode(0xFFFFFFFF), U"A");
    EXPECT_EQ(cmap.FindUnicode(0), std::nullopt);
}

TEST(CMapParser, RejectsInvalidCharacterIdentifiers) {
    auto cmap = parse({
        make_token(Type::Operator, "begincidchar"),
        make_token(Type::String, "\x01"), make_token(Type::Number, "-5"),
        make_token(Type::String, "\x02"), make_token(Type::Number, "99999999999"),
        make_token(Type::String, "\x03"), make_token(Type::Number, "+-."),
        make_token(Type::String, "\x04"), make_token(Type::Number, "2147483647"),
    });

    EXPECT_EQ(cmap.FindCID(1), std::nullopt);
    EXPECT_EQ(cmap.FindCID(2), std::nullopt);
    EXPECT_EQ(cmap.FindCID(3), std::nullopt);
    EXPECT_EQ(cmap.FindCID(4), 2147483647u);
}

TEST(CMapParser, ReadsTheWritingMode) {
    EXPECT_TRUE(parse({make_token(Type::Name, "WMode"), make_token(Type::Number, "1"),
        make_token(Type::Operator, "def")}).IsVertical());
    EXPECT_FALSE(parse({make_token(Type::Name, "Other"), make_token(Type::Number, "1"),
        make_token(Type::Operator, "def")}).IsVertical());
    EXPECT_FALSE(parse({make_token(Type::Operator, "def")}).IsVertical());
}
