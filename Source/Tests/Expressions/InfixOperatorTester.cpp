#include <doctest/doctest.h>
#include "Viper/Sqlite3/QueryBuilder.hpp"
#include "Viper/Viper.hpp"

using namespace Viper;

TEST_SUITE("InfixOperator") {
  TEST_CASE("infix_symbols") {
    REQUIRE(get_symbol(InfixOperator::Type::ADD) == "+");
    REQUIRE(get_symbol(InfixOperator::Type::SUBTRACT) == "-");
    REQUIRE(get_symbol(InfixOperator::Type::MULTIPLY) == "*");
    REQUIRE(get_symbol(InfixOperator::Type::DIVIDE) == "/");
    REQUIRE(get_symbol(InfixOperator::Type::LESS_THAN) == "<");
    REQUIRE(get_symbol(InfixOperator::Type::LESS_THAN_OR_EQUAL) == "<=");
    REQUIRE(get_symbol(InfixOperator::Type::EQUAL) == "=");
    REQUIRE(get_symbol(InfixOperator::Type::NOT_EQUAL) == "<>");
    REQUIRE(get_symbol(InfixOperator::Type::GREATER_THAN_OR_EQUAL) == ">=");
    REQUIRE(get_symbol(InfixOperator::Type::GREATER_THAN) == ">");
    REQUIRE(get_symbol(InfixOperator::Type::AND) == "AND");
    REQUIRE(get_symbol(InfixOperator::Type::OR) == "OR");
  }

  TEST_CASE("infix_operator_overloading") {
    SUBCASE("Overload of two expressions.") {
      auto o = sym("a") + sym("b");
      std::string query;
      Sqlite3::build_query(o, query);
      REQUIRE(query == "(a + b)");
    }
    SUBCASE("Overload of left expression and right literal.") {
      auto o = sym("a") + 5;
      std::string query;
      Sqlite3::build_query(o, query);
      REQUIRE(query == "(a + 5)");
    }
    SUBCASE("Overload of left literal and right expression.") {
      auto o = 123 + sym("b");
      std::string query;
      Sqlite3::build_query(o, query);
      REQUIRE(query == "(123 + b)");
    }
    SUBCASE("Overload of string literal and right expression.") {
      auto o = "hello\nworld" + sym("b");
      std::string query;
      Sqlite3::build_query(o, query);
      REQUIRE(query == "(\"hello\\nworld\" + b)");
    }
  }

  TEST_CASE("logical_predicates") {
    auto check = [] (const std::vector<Expression>& predicates,
        const std::string& expected_and, const std::string& expected_or) {
      auto query = std::string();
      Sqlite3::build_query(conjunction(predicates), query);
      REQUIRE(query == expected_and);
      query.clear();
      Sqlite3::build_query(disjunction(predicates), query);
      REQUIRE(query == expected_or);
    };
    check({}, "1", "0");
    check({sym("a")}, "a", "a");
    check({sym("a"), sym("b"), sym("c"), sym("d")},
      "((a AND b) AND (c AND d))", "((a OR b) OR (c OR d))");
    check({sym("a"), sym("b"), sym("c"), sym("d"), sym("e")},
      "(((a AND b) AND (c AND d)) AND e)", "(((a OR b) OR (c OR d)) OR e)");
  }

  TEST_CASE("large_logical_predicates") {
    class Visitor final : public ExpressionVisitor {
      public:
        InfixOperator::Type m_type;
        int m_depth;
        int m_count;

        explicit Visitor(InfixOperator::Type type)
          : m_type(type),
            m_depth(0),
            m_count(0) {}

        void visit(const InfixOperator& expression) override {
          REQUIRE(expression.get_type() == m_type);
          ++m_depth;
          REQUIRE(m_depth <= 12);
          expression.get_left().apply(*this);
          expression.get_right().apply(*this);
          --m_depth;
        }

        void visit(const LiteralExpression& expression) override {
          REQUIRE(expression.get_value() == std::to_string(m_count));
          ++m_count;
        }
    };
    const auto COUNT = 3290;
    auto predicates = std::vector<Expression>();
    for(auto i = 0; i < COUNT; ++i) {
      predicates.push_back(literal(i));
    }
    auto check = [&] (InfixOperator::Type type, const Expression& expression) {
      auto visitor = Visitor(type);
      expression.apply(visitor);
      REQUIRE(visitor.m_count == COUNT);
    };
    check(InfixOperator::Type::AND, conjunction(predicates));
    check(InfixOperator::Type::OR, disjunction(predicates));
  }
}
