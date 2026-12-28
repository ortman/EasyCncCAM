#ifndef _GCODE_GENERATOR_HPP_
#define _GCODE_GENERATOR_HPP_

#include <Core/Core.h>
#include "GCodeMach3.hpp"

using namespace Upp;

class GCodeGenerator {
	static String compactNumber(double value) {
		String number = FormatDouble(value, 6, FD_FIX);
		number.Replace(".", "P");
		return number;
	}

public:
	template <class T>
	static String Generate(const Vector<Operation*> &operations) {
		String s;
		T g;
		s << g.Start();
		s << g.Label(1, "Program name");
		s << g.CoordinateSystem(1);
		s << g.AbsolutePos();
		s << g.SetFlat(GCode::XY);
		s << g.ToolCompensationOff();
		s << g.CiclesOff();
		//s << G00; // ???
		s << g.ToolLenCorrectionOff();
		s << g.Metric();
			
		for (Operation *op : operations) {
			if (op->getTool().isValid()) {
				s << g.Comment(op->ToString());
				s << op->gcode(g);
			} else {
				ErrorOK(Format(t_("Tool (%s) is not valid parameters!"), op->getTool().ToString()));
			}
		}

		s << g.CoolantOff();
		s << g.SpindeleOff();
		s << g.End();

		return s;
	}

	static String GenerateFileName(const Vector<Operation*>& operations,
	                               const Index<String>& usedNames = Index<String>()) {
		if (operations.IsEmpty() || !Settings::isValidFileExt()) return "";
		const Tool& tool = operations[0]->getTool();
		double depth = 0.;
		int count = 0;
		for (Operation* o : operations) {
			depth = max(depth, o->getDepth());
			OperationDrill* dr = dynamic_cast<OperationDrill*>(o);
			if (dr) count += dr->getDrills().GetCount();
		}
		String base;
		String diameter = String(tool.type == Tool::Thread ? "T" : "D") + compactNumber(tool.diameter);
		if (Settings::fileNameStyle == Settings::Detailed) {
			base = Format(String(tool.type == Tool::Thread ? "T" : "D") + "%0.4g`x%0.5g", tool.diameter, depth);
			if (count) base << "(" << count << ")";
		} else {
			base = diameter + "X" + compactNumber(depth);
			if (count && Settings::fileNameStyle == Settings::Compact) base << "N" << count;
		}

		const String ext = "." + Settings::exportExtension();
		const bool short83 = Settings::fileNameStyle == Settings::Short83;
		if ((!short83 || base.GetCount() <= 8) && usedNames.Find(ToUpper(base + ext)) < 0)
			return base + ext;

		// Prefer a readable diameter, even if the full name is too long or already used.
		for (int n = 1; ; ++n) {
			String name = base + "V" + IntStr(n);
			if (short83) {
				name = diameter + (diameter.GetCount() <= 5 ? Format("N%02d", n) : Format("N%d", n));
				if (name.GetCount() > 8) name = Format("D%07d", n);
			}
			if (usedNames.Find(ToUpper(name + ext)) < 0) return name + ext;
		}
	}

	static String GetSaveDirectory() {
		Array<FileSystemInfo::FileInfo> root;
		#ifdef PLATFORM_WIN32
			root = StdFileSystemInfo().Find(Null);
			for (int i = 0; i < root.GetCount(); i++) {
				String n = root[i].filename;
				if (n != "A:\\" && n != "B:\\" && root[i].root_style == FileSystemInfo::ROOT_REMOVABLE) {
					return n;
				}
			}
		#endif

		#ifdef PLATFORM_POSIX
			root = StdFileSystemInfo().Find("/media/*");
			for (int i = 0; i < root.GetCount(); i++) {
				String fn = root[i].filename;
				if (*fn != '.' && fn.Find("floppy") < 0)
					return "/media/" + fn;
			}
		#endif

		return "";
	}
};

#endif
