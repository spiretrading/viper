#include <iterator>
#include <stdexcept>
#include <vector>
#include <doctest/doctest.h>
#include "Viper/Sqlite3/Sqlite3.hpp"

using namespace Viper;
using namespace Viper::Sqlite3;

TEST_SUITE("Sqlite3Connection") {
  TEST_CASE("has_table") {
    auto connection = Connection(":memory:");
    connection.open();
    REQUIRE_FALSE(connection.has_table("items"));
    connection.execute("CREATE TABLE items(value INTEGER);");
    REQUIRE(connection.has_table("items"));
  }

  TEST_CASE("select_error") {
    auto connection = Connection(":memory:");
    connection.open();
    auto row = Row<int>("value");
    auto values = std::vector<int>();
    auto query = select(row, "overflow", std::back_inserter(values));
    SUBCASE("first_row") {
      connection.execute(
        "CREATE VIEW overflow AS SELECT abs(-9223372036854775808) AS value;");
      REQUIRE_THROWS_WITH_AS(
        connection.execute(query), "integer overflow", ExecuteException);
      REQUIRE(values.empty());
    }
    SUBCASE("second_row") {
      connection.execute("CREATE VIEW overflow AS SELECT 1 AS value "
        "UNION ALL SELECT abs(-9223372036854775808);");
      REQUIRE_THROWS_WITH_AS(
        connection.execute(query), "integer overflow", ExecuteException);
      REQUIRE(values == std::vector<int>{1});
    }
    values.clear();
    connection.execute("CREATE TABLE items(value INTEGER);");
    auto items = select(row, "items", std::back_inserter(values));
    connection.execute(items);
    REQUIRE(values.empty());
    connection.execute("INSERT INTO items VALUES(42);");
    connection.execute(items);
    REQUIRE(values == std::vector<int>{42});
  }

  TEST_CASE("row_extraction_error") {
    auto connection = Connection(":memory:");
    connection.open();
    connection.execute("CREATE TABLE items(value INTEGER);");
    connection.execute("INSERT INTO items VALUES(1);");
    auto row = Row<int>().add_column("value", [] (int value) {
      return value;
    }, [] (int&, int) {
      throw std::runtime_error("extraction failed");
    });
    auto value = 0;
    REQUIRE_THROWS_WITH_AS(connection.execute(select(row, "items", &value)),
      "extraction failed", std::runtime_error);
    connection.execute("DROP TABLE items;");
  }
}
