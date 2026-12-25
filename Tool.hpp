#ifndef _TOOL_HPP_
#define _TOOL_HPP_

#include <CtrlLib/CtrlLib.h>

using namespace Upp;

struct Tool : ValueType<Tool, 10013, Comparable<Tool, Moveable<Tool>>> {
	enum Type {
		None = 0,
		Drill = 1,
		Mill,
		Thread
	};
	Tool::Type type;
	double diameter;
	double length;
	int speed;
	int feedRateXY;
	int feedRateZ;
	double threadStep;
	// Older tool presets carried a specific thread size. Keep it as an operation default.
	double initialHoleDiameter = 0.;

	Tool() : Tool(Drill, 0., 10., 6000, 0, 0, 0.) {}
	Tool(Tool::Type t, double d, double l,
			int s, int fXY, int fZ,
			double tS) :
			type(t), diameter(d), length(l),
			speed(s), feedRateXY(fXY), feedRateZ(fZ),
			threadStep(tS) {
	}
	Tool(const Value& v) {
		*this = v.Get<Tool>();
	}

	operator Value() const {
		return RichValue<Tool>(*this);
	}

	int Compare(const Tool& o) const {
		return CombineCompare((int)type, (int)o.type)(diameter, o.diameter)(length, o.length)
			(threadStep, o.threadStep)(initialHoleDiameter, o.initialHoleDiameter)
			(speed, o.speed)(feedRateXY, o.feedRateXY)(feedRateZ, o.feedRateZ);
	}

	using GroupKey = Tuple<int, double, double>;
	GroupKey groupingKey() const {
		return GroupKey((int)type, diameter, length);
	}
	
	void Serialize(Stream& s) {
		int t = type;
		s % t % diameter % length;
	}
	
	String ToString() const {
		if (type == Thread) {
			String label = String("Ø") << DblStr(diameter) << " P" << DblStr(threadStep);
			if (initialHoleDiameter > 0.) label << " M" << DblStr(initialHoleDiameter);
			return label;
		}
		return typeToString(type, true) + " " + DblStr(diameter);
	}
	
	hash_t GetHashValue() const {
		return CombineHash((int)type, diameter, length) << threadStep << initialHoleDiameter
			<< speed << feedRateXY << feedRateZ;
	}
	
	Tool(const Nuller&) : Tool() { diameter = Null; }
	bool IsNullInstance() const { return IsNull(diameter); }
	
	static String typeToString(Type type, bool localize = false) {
		switch (type) {
			case Mill: return localize ? t_("Mill") : "Mill";
			case Thread: return localize ? t_("Thread") : "Thread";
			case Drill: return localize ? t_("Drill") : "Drill";
			default: return localize ? t_("None") : "None";
		}
	}
	
	static Type typeFromString(String type) {
		if (type == "Mill") return Mill;
		if (type == "Drill") return Drill;
		if (type == "Thread") return Thread;
		if (type == t_("Mill")) return Mill;
		if (type == t_("Drill")) return Drill;
		if (type == t_("Thread")) return Thread;
		return None;
	}
	
	void Xmlize(XmlIO& xio) { XmlizeByJsonize(xio, *this); };
	
	void Jsonize(JsonIO& json) {
		if (json.IsStoring()) {
			String t = typeToString(type);
			json
				("type", t)
				("diameter", diameter)
				("length", length)
				("speed", speed)
				("feedrateXY", feedRateXY)
				("feedrateZ", feedRateZ)
				("threadStep", threadStep)
			;
			if (type == Thread && initialHoleDiameter > 0.)
				json("initialHoleDiameter", initialHoleDiameter);
		} else {
			Value v = json.Get();
			if (!v.IsNull()) {
				type = typeFromString(v["type"]);
				diameter = v["diameter"];
				length = v["length"];
				speed = v["speed"];
				feedRateXY = v["feedrateXY"];
				feedRateZ = v["feedrateZ"];
				initialHoleDiameter = 0.;
				if (type == Thread) {
					Value oldCutter = v["toolDiameter"];
					if (oldCutter.IsNull()) oldCutter = v["threadToolDiameter"];
					if (!oldCutter.IsNull()) {
						initialHoleDiameter = diameter;
						diameter = oldCutter;
					} else {
						initialHoleDiameter = Nvl((double)v["initialHoleDiameter"], 0.);
					}
				}
				threadStep = Nvl((double)v["threadStep"], 0.);
			}
		}
	}
	
	int PolyCompare(const Value& v) const {
		return Compare(v);
	}
	
	bool isValid() const {
		if (type != Drill && type != Mill && type != Thread) return false;
		if (!IsFin(diameter) || diameter <= 0.) return false;
		if (!IsFin(length) || length <= 0.1) return false;
		if (speed < 1) return false;
		if (type == Drill ? feedRateXY != 0 : feedRateXY <= 0) return false;
		if (feedRateZ <= 0) return false;
		if (type == Thread && (!IsFin(threadStep) || threadStep <= 0.)) return false;
		return true;
	}
	
	static dword ValueTypeNo() { return 10013; }
};

INITBLOCK {
    Value::Register<Tool>();
}

#endif
