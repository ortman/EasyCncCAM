#ifndef EDIT_FORMULA_HPP
#define EDIT_FORMULA_HPP

#include <CtrlLib/CtrlLib.h>
#include <limits>

class EditFormula : private Upp::CtrlFrame, public Upp::EditDouble {
private:
	static constexpr double invalid = std::numeric_limits<double>::quiet_NaN();

	int resultWidth(int width) const {
		return Upp::min(Upp::Zx(40), width / 3);
	}

	void FrameLayout(Upp::Rect& rect) override {
		rect.right -= resultWidth(rect.Width());
		rect.Deflate(1);
	}

	void FrameAddSize(Upp::Size& size) override {
		size.cx += Upp::Zx(40) + 2;
		size.cy += 2;
	}

	void FramePaint(Upp::Draw& draw, const Upp::Rect& rect) override {
		Upp::Rect input = rect;
		input.right -= resultWidth(rect.Width());
		double value = GetData();
		if (!Upp::IsFin(value)) {
			Upp::DrawFrame(draw, input, Upp::Red());
			return;
		}

		Upp::String result = Upp::FormatDouble(value, 3, Upp::FD_FIX);
		if (result == "-0") result = "0";
		Upp::Font font = GetFont();
		int x = input.right + Upp::Zx(4);
		int available = rect.right - x;
		if (available <= 0) return;
		draw.Clip(x, rect.top, available, rect.Height());
		draw.DrawText(x, rect.top + (rect.Height() - font.GetCy()) / 2, result, font, Upp::SColorDisabled());
		draw.End();
	}

	struct Parser {
		const char* cursor;

		void skipSpaces() {
			while (*cursor == ' ' || *cursor == '\t') ++cursor;
		}

		double number() {
			skipSpaces();
			bool negative = *cursor == '-';
			if (negative || *cursor == '+') {
				++cursor;
				skipSpaces();
			}

			double value;
			if ((*cursor == 'P' || *cursor == 'p') && (cursor[1] == 'I' || cursor[1] == 'i')) {
				cursor += 2;
				value = M_PI;
			} else {
				if (!Upp::IsDigit(*cursor) &&
				    !((*cursor == '.' || *cursor == ',') && Upp::IsDigit(cursor[1])))
					return invalid;
				value = Upp::ScanDouble(cursor, &cursor, true);
				if (!Upp::IsFin(value) || cursor[-1] == 'e' || cursor[-1] == 'E' ||
				    cursor[-1] == '+' || cursor[-1] == '-') return invalid;
			}
			return negative ? -value : value;
		}

		double term() {
			double value = number();
			skipSpaces();
			while (*cursor == '*' || *cursor == '/') {
				char op = *cursor++;
				double rhs = number();
				if (op == '/' && rhs == 0.) return invalid;
				value = op == '*' ? value * rhs : value / rhs;
				if (!Upp::IsFin(value)) return invalid;
				skipSpaces();
			}
			return value;
		}

		double expression() {
			double value = term();
			while (*cursor == '+' || *cursor == '-') {
				char op = *cursor++;
				double rhs = term();
				value = op == '+' ? value + rhs : value - rhs;
			}
			return *cursor == 0 ? value : invalid;
		}
	};

public:
	EditFormula() {
		Tip(Upp::t_("Number or formula, e.g. PI / 2"));
		NoAutoFormat();
		Transparent();
		InsertFrame(0, *this);
	}

	int Filter(int chr) const override {
		if (Upp::IsDigit(chr) || chr == ' ' || chr == '.' || chr == ',' ||
		    chr == '+' || chr == '-' || chr == '*' || chr == '/' ||
		    chr == 'P' || chr == 'p' || chr == 'I' || chr == 'i' || chr == 'E' || chr == 'e')
			return chr;
		return 0;
	}

	Upp::Value Scan(const Upp::Value& text) const override {
		Upp::String input = text;
		Parser parser{input.Begin()};
		parser.skipSpaces();
		if (!*parser.cursor) {
			if (IsNotNull()) return invalid;
			return Upp::Null;
		}

		double value = parser.expression();
		if (!Upp::IsFin(value) || value < GetMin() || value > GetMax()) return invalid;
		return value;
	}
};

#endif
