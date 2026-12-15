#pragma once

#include <charconv>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// A line-oriented CSV source. Infer the numeric field positions once, so
// missing measurements on later rows don't move the positions between layers.
class CsvSource {
public:
	struct Field {
		std::optional<double> number;
		bool blank;
	};
	using Row = std::vector<Field>;

	std::optional<Row> read(std::string_view line) {
		const auto fields = split(line);
		if (m_header.empty()) {
			m_header = fields;
			return std::nullopt;
		}
		if (fields.size() != m_header.size())
			throw std::runtime_error("CSV row has a different number of fields than the header");

		Row row;
		row.reserve(fields.size());
		for (const auto &field : fields)
			row.push_back(to_field(field));
		if (!m_mapped) {
			for (size_t i = 0; i < row.size(); ++i)
				if (row[i].number || row[i].blank)
					m_columns.push_back(i);
			m_mapped = true;
		}
		return row;
	}

	std::optional<double> value(const Row &row, unsigned position) const {
		const auto &field = row[column(position)];
		if (!field.number && !field.blank)
			throw std::runtime_error("non-numeric CSV value in column '" + label(position) + "'");
		return field.number;
	}

	const std::string &label(unsigned position) const {
		return m_header[column(position)];
	}

private:
	std::vector<std::string> m_header;
	std::vector<size_t> m_columns;
	bool m_mapped = false;

	size_t column(unsigned position) const {
		if (position == 0 || position > m_columns.size())
			throw std::runtime_error("CSV numeric position " + std::to_string(position) + " is out of range");
		return m_columns[position - 1];
	}

	static Field to_field(std::string_view field) {
		const auto first = field.find_first_not_of(" \t");
		if (first == std::string_view::npos)
			return {std::nullopt, true};
		field = field.substr(first, field.find_last_not_of(" \t") - first + 1);
		if (field.starts_with('+'))
			field.remove_prefix(1);
		double number{};
		const auto end = field.data() + field.size();
		const auto [ptr, ec] = std::from_chars(field.data(), end, number);
		if (ec == std::errc{} && ptr == end && std::isfinite(number))
			return {number, false};
		return {std::nullopt, false};
	}

	static std::vector<std::string> split(std::string_view line) {
		if (line.ends_with('\r'))
			line.remove_suffix(1);
		std::vector<std::string> fields;
		for (;;) {
			std::string field;
			if (line.starts_with('"')) {
				line.remove_prefix(1);
				for (;;) {
					const auto quote = line.find('"');
					if (quote == std::string_view::npos)
						throw std::runtime_error("unterminated quoted CSV field");
					field.append(line.substr(0, quote));
					line.remove_prefix(quote + 1);
					if (!line.starts_with('"'))
						break;
					field += '"';
					line.remove_prefix(1);
				}
			} else {
				const auto comma = line.find(',');
				field = line.substr(0, comma);
				line.remove_prefix(field.size());
			}
			fields.push_back(std::move(field));
			if (line.empty())
				return fields;
			if (!line.starts_with(','))
				throw std::runtime_error("expected a comma after quoted CSV field");
			line.remove_prefix(1);
		}
	}
};
