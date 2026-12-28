#ifndef _OPERATION_HPP_
#define _OPERATION_HPP_

#include <CtrlLib/CtrlLib.h>
#include <initializer_list>

#include "EditFormula.hpp"

class OperationDiameterEdit : public EditFormula {
public:
	void LostFocus() override {
		EditFormula::LostFocus();
		const Upp::Value value = GetData();
		if (value.IsError() || Upp::IsNull(value)) WhenAction();
	}
};

#define LAYOUTFILE <EasyCncCAM/OperationTab.lay>
#include <CtrlCore/lay.h>
#include "Tool.hpp"
#include "Settings.hpp"
#include "GCode.h"

using namespace Upp;

class Operation : public Moveable<Operation> {
protected:
	Tool tool;
	double diameter = 0.;
	double depth = Null;
	double safeToolH = -5.;

	static double standardThreadDiameter(double cutter, double pitch) {
		// ISO 261:1998, table 2. General-purpose metric sizes, excluding special cases.
		static const struct {
			double pitch;
			std::initializer_list<double> sizes;
		} threads[] = {
			{0.2,  {1, 1.1, 1.2, 1.4, 1.6, 1.8}},
			{0.25, {1, 1.1, 1.2, 2, 2.2}},
			{0.3,  {1.4}},
			{0.35, {1.6, 1.8, 2.5, 3, 3.5}},
			{0.4,  {2}},
			{0.45, {2.2, 2.5}},
			{0.5,  {3, 4, 4.5, 5, 5.5, 6}},
			{0.6,  {3.5}},
			{0.7,  {4}},
			{0.75, {4.5, 5.5, 6, 7, 8, 9, 10, 11, 12}},
			{0.8,  {5}},
			{1,    {6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 20, 22, 24, 25, 27, 28, 30, 32, 33}},
			{1.25, {8, 9, 10, 11, 12}},
			{1.5,  {10, 11, 12, 14, 15, 16, 17, 18, 20, 22, 24, 25, 26, 27, 28, 30, 32, 33,
			        36, 38, 39, 40, 42, 45, 48, 50, 52, 55, 56, 58, 60, 62, 64, 65, 68, 70, 72, 75, 76, 82}},
			{1.75, {12}},
			{2,    {14, 15, 16, 18, 20, 22, 24, 25, 27, 28, 30, 32, 33, 36, 38, 39, 40, 42,
			        45, 48, 50, 52, 55, 56, 58, 60, 62, 64, 65, 68, 70, 72, 75, 76, 78, 80, 82,
			        85, 90, 95, 100, 105, 110, 115, 120, 125, 130, 135, 140, 145, 150, 160}},
			{2.5,  {18, 20, 22}},
			{3,    {24, 27, 28, 30, 32, 33, 36, 38, 39, 40, 42, 45, 48, 50, 52, 55, 56, 58,
			        60, 62, 64, 65, 68, 70, 72, 75, 76, 78, 80, 82, 85, 90, 95, 100, 105, 110,
			        115, 120, 125, 130, 135, 140, 145, 150, 155, 160, 165, 170, 175, 180, 185,
			        190, 195, 200, 205, 210, 215, 220, 225, 230, 240, 245, 250}},
			{3.5,  {30, 32, 33}},
			{4,    {36, 38, 39, 45, 48, 50, 55, 56, 58, 60, 62, 64, 65, 68, 70, 72, 75, 76,
			        78, 80, 82, 85, 90, 95, 100, 105, 110, 115, 120, 125, 130, 135, 140, 145,
			        150, 155, 160, 165, 170, 175, 180, 185, 190, 195, 200, 205, 210, 215, 220,
			        225, 230, 240, 245, 250, 255, 260, 265, 270, 275, 280, 285, 290, 295, 300}},
			{4.5,  {40, 42, 45}},
			{5,    {48, 50, 52}},
			{5.5,  {55, 56, 58}},
			{6,    {60, 62, 64, 65, 68, 70, 72, 75, 76, 82, 85, 90, 95, 100, 105, 110, 115,
			        120, 125, 130, 135, 140, 145, 150, 155, 160, 165, 170, 175, 180, 185, 190,
			        195, 200, 205, 210, 215, 220, 225, 230, 240, 245, 250, 255, 260, 265, 270,
			        275, 280, 285, 290, 295, 300}},
			{8,    {120, 130, 135, 140, 145, 150, 155, 160, 165, 170, 175, 180, 185, 190, 195,
			        200, 210, 220, 230, 250, 260, 280, 290, 300}}
		};
		if (!IsFin(cutter) || cutter <= 0. || !IsFin(pitch)) return 0.;
		for (const auto& thread : threads) {
			if (abs(thread.pitch - pitch) > 1e-8) continue;
			for (double size : thread.sizes) {
				if (cutter <= 0.7 * size + 1e-9) return size;
			}
			break;
		}
		return 0.;
	}
	
	void DrawText(DrawPainter &p, double scale, double x, double y, double angle, const String& str, const Font& font, const Color& color) {
		p.Begin();
		p.Translate(x, y);
		p.Scale(1. / scale, -1. / scale);
		p.Rotate(-angle);
		Size sz = GetTextSize(str, font);
		p.Rectangle(0., 0., sz.cx, sz.cy);
		p.Fill(Settings::viewerBG);
		p.Text(0., 0., str, font);
		p.Fill(color);
		p.End();
	}
		
	void DrawMeasureArrow(DrawPainter &p, double scale, double x, double y, double angle) {
		p.Move(x, y);
		double arrowSize = Settings::measurersArrowSize / scale;
		p.Line(x + arrowSize * cos(angle - Settings::measurersArrowAngle),
		       y - arrowSize * sin(angle - Settings::measurersArrowAngle));
		p.Line(x + arrowSize * cos(angle + Settings::measurersArrowAngle),
		       y - arrowSize * sin(angle + Settings::measurersArrowAngle));
		p.Line(x, y);
		p.Fill(Settings::measurersColor);
	}
	
	void DrawMeasureDiameter(DrawPainter &p, double scale, double x, double y, double diameter, const String& text, double angle = 45.) {
		Size textSize = GetTextSize(text, Settings::measurersFont);
		double radius = diameter / 2.;
		double anglePI = angle * M_PI / 180.;
		double xD = (radius + 20. / scale) * cos(anglePI);
		double yD = (radius + 20. / scale) * sin(anglePI);
		int leftAngle = (int)angle % 360;
		bool leftText = leftAngle > 90 && leftAngle < 270;
		DrawText(p, scale,
		        (x + xD) - (leftText ? textSize.cx / scale : 0.),
		        (y + yD) + textSize.cy / scale,
		        0., text, Settings::measurersFont, Settings::measurersColor);
		p.Move(x - xD, y - yD);
		p.Line(x + xD, y + yD);
		p.Line(x + xD + (leftText ? -textSize.cx : textSize.cx) / scale, y + yD);
		p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
		DrawMeasureArrow(p, scale, (x + radius * cos(anglePI)), (y + radius * sin(anglePI)), -anglePI);
		DrawMeasureArrow(p, scale, (x - radius * cos(anglePI)), (y - radius * sin(anglePI)), -anglePI + M_PI);
	}
	
	void DrawMeasureRadius(DrawPainter &p, double scale, double x, double y, double radius, const String& text, double angle = 45.) {
		Size textSize = GetTextSize(text, Settings::measurersFont);
		double anglePI = angle * M_PI / 180.;
		double xD = (radius + 30. / scale) * cos(anglePI);
		double yD = (radius + 30. / scale) * sin(anglePI);
		int leftAngle = (int)angle % 360;
		bool leftText = leftAngle > 90 && leftAngle < 270;
		DrawText(p, scale,
		         (x + xD) - (leftText ? textSize.cx / scale : 0.),
		         (y + yD) + textSize.cy / scale,
		         0., text, Settings::measurersFont, Settings::measurersColor);
		p.Move(x, y);
		p.Line(x + xD, y + yD);
		p.Line(x + xD + (leftText ? -textSize.cx : textSize.cx) / scale, y + yD);
		p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
		DrawMeasureArrow(p, scale, x + radius * cos(anglePI), y + radius * sin(anglePI), -anglePI);
	}
	
	void DrawMeasureLine(DrawPainter &p, double scale, double x1, double y1, double x2, double y2, const String& text, double shift = DOUBLE_NULL) {
		double cx = x2 - x1;
		double cy = y2 - y1;
		double angle = atan(cy / cx);
		double len = sqrt(sqr(cx) + sqr(cy));
		double shiftL = (shift == DOUBLE_NULL) ? len * 0.1 : shift;
		double shiftV = shiftL + 5. / scale;
		double sX = x1 + shiftL * cos(angle - M_PI_2);
		double sY = y1 + shiftL * sin(angle - M_PI_2);
		double eX = sX + len * cos(angle);
		double eY = sY + len * sin(angle);
		String str = text.IsEmpty() ? DblStr(round(len)) : text;
		Size txtSz = GetTextSize(str, Settings::measurersFont);
		double txtShiftLen = (len - txtSz.cx / scale) / 2.;
		DrawText(p, scale,
			sX + txtShiftLen * cos(angle),
			sY + txtShiftLen * sin(angle),
			angle,
			str,
			Settings::measurersFont, Settings::measurersColor);
    p.Move(sX, sY); p.Line(eX, eY);
    p.Move(x1, y1); p.Line(x1 + shiftV * cos(angle - M_PI_2), y1 + shiftV * sin(angle - M_PI_2));
    p.Move(x2, y2); p.Line(x2 + shiftV * cos(angle - M_PI_2), y2 + shiftV * sin(angle - M_PI_2));
    p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
		DrawMeasureArrow(p, scale, sX, sY, -angle);
		DrawMeasureArrow(p, scale, eX, eY, M_PI - angle);
	}
	
public:
	virtual ~Operation() {};
	
	virtual Rectf getRect() {return {0., 0., 1., 1.};};
	
	virtual String ToString() {
		return t_("Operation");
	}
	
	virtual void Draw(DrawPainter &p, Rectf& viewRect, double scale, bool isMeasurers = false) {
	}
	
	virtual void calculate() {
	}
	
	Tool& getTool() {
		return tool;
	}
	
	void setTool(const Tool& tool) {
		if (this->tool == tool) return;
		this->tool = tool;
		diameter = tool.diameter;
		if (tool.type == Tool::Mill) diameter = 1.5 * tool.diameter;
		if (tool.type == Tool::Thread) {
			diameter = tool.initialHoleDiameter > 0. ? tool.initialHoleDiameter
			                                      : standardThreadDiameter(tool.diameter, tool.threadStep);
		}
		calculate();
	}
	
	double getDiameter() const { return diameter; }
	
	void setDiameter(double d) {
		if (tool.type == Tool::Drill) return;
		if (tool.type == Tool::Mill && (!IsFin(d) || d <= tool.diameter)) return;
		diameter = IsFin(d) && d > 0. ? d : 0.;
	}
	
	void updateDiameterField(EditFormula& field) const {
		field.Enable(tool.type != Tool::Drill);
		field.Min(tool.type == Tool::Mill ? tool.diameter + 0.000001 : 0.);
		field <<= diameter > 0. ? diameter : double(Null);
	}
	
	void editDiameter(EditFormula& field) {
		Value value = field.GetData();
		if (!value.IsError()) setDiameter(value);
		if (tool.type == Tool::Mill && !field.HasFocus()) field <<= diameter;
	}
	
	double getDepth() {return depth;}
	
	void setDepth(double d) {depth = d;}
	
	virtual const String gcode(GCode& g) {
		return "";
	}
	
	static String MesureValString(double value) {
		return FormatDouble(value, 3, Upp::FD_FIX);
	}
};


#endif