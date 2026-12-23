"""Published covering records, transcribed from Erich Friedman's Packing Center
(github.com/erich-friedman/erich-friedman.github.io, commit f3fc987, 22 December 2026).

value : lower end of what the page states (its decimals are truncated, marked with +)
slack : one unit in the last printed digit, or 0 when an exact expression is given.
A new covering counts as an improvement only above value + slack.
"""
import json, math
r3, r2 = math.sqrt(3), math.sqrt(2)
E = 0.0
def d(v, digits): return (v, 10.0 ** -digits)
tables = {
 "tri-circle": {1: (r3/6, E, "trivial", ""), 2: (r3/4, E, "Erich Friedman", "1997"), 3: ((38*r3-9)/109, E, "Maurizio Morandi", "June 2009"),
  4: ((9*r3-2*math.sqrt(22))/10, E, "Trevor Green", "July 1999"), 5: ((79*r3-3*math.sqrt(79))/152, E, "Maurizio Morandi", "June 2009"),
  6: (r3/2, E, "trivial", ""), 7: (*d(.892,3), "Maurizio Morandi", "July 2009"), 8: ((453*r3-3*math.sqrt(347))/752, E, "Maurizio Morandi", "June 2009"),
  9: (*d(1.01456,5), "Abdulfayyod Mukhamedov", "September 2026"), 10: ((31*r3-math.sqrt(103))/40, E, "David Cantrell", "July 2005"),
  11: (*d(1.14249,5), "Luke Genovese", "December 2026"), 12: (*d(1.18644,5), "Abdulfayyod Mukhamedov", "September 2026"),
  13: ((40*r3-math.sqrt(165))/45, E, "Maurizio Morandi", "August 2009"), 14: (*d(1.290,3), "Maurizio Morandi", "August 2009"),
  15: (*d(1.343,3), "Maurizio Morandi", "August 2009"), 16: (*d(1.392,3), "Maurizio Morandi", "August 2009"),
  17: (*d(1.434,3), "Maurizio Morandi", "August 2009"), 18: (*d(1.475,3), "Maurizio Morandi", "August 2009")},
 "square-triangle": {1: (math.sqrt(6)-r2, E, "trivial", ""), 2: (*d(1.322,3), "Maurizio Morandi", "March 2009"), 3: (*d(2.108,3), "David Cantrell", "August 2002"),
  4: (4/r3, E, "David Cantrell", "August 2002"), 5: (*d(2.534,3), "Maurizio Morandi", "April 2009"), 6: (*d(3.168,3), "David Cantrell", "August 2002"),
  7: (*d(3.327,3), "Maurizio Morandi", "May 2009"), 8: (*d(3.495,3), "Maurizio Morandi", "April 2009"), 9: (*d(3.711,3), "Maurizio Morandi", "May 2009"),
  10: (*d(4.20424,5), "Abdulfayyod Mukhamedov", "September 2026"), 11: (*d(4.35736,5), "Abdulfayyod Mukhamedov", "September 2026"),
  12: (*d(4.50628,5), "Abdulfayyod Mukhamedov", "September 2026")},
 "square-circle": {1: (.5, E, "trivial", ""), 2: (2-r2, E, "Trevor Green (proved)", "August 1999"), 3: (*d(.794,3), "Trevor Green (proved)", "August 1999"),
  4: (1.0, E, "Trevor Green (proved)", "August 1999"), 5: (*d(1.028,3), "Maurizio Morandi", "April 2009"), 6: (*d(1.126,3), "Erich Friedman", "August 1999"),
  7: (*d(1.24188,5), "Abdulfayyod Mukhamedov", "September 2026"), 8: (*d(1.37642,5), "Abdulfayyod Mukhamedov", "September 2026"), 9: (1.5, E, "trivial", ""),
  10: (*d(1.546,3), "Trevor Green", "August 1999"), 11: (*d(1.608,3), "Maurizio Morandi", "March 2009"), 12: (*d(1.71239,5), "Abdulfayyod Mukhamedov", "September 2026"),
  13: (*d(1.78149,5), "Abdulfayyod Mukhamedov", "September 2026"), 14: (*d(1.883,3), "David Cantrell", "July 2002"), 15: (*d(1.991,3), "Maurizio Morandi", "April 2009"),
  16: (*d(2.007,3), "Maurizio Morandi", "May 2009"), 17: (*d(2.04718,5), "Abdulfayyod Mukhamedov", "September 2026"), 18: (*d(2.12480,5), "Abdulfayyod Mukhamedov", "September 2026")},
 "tri-triangle": {1: (1, E, "trivial", ""), 2: (1, E, "trivial", ""), 3: (1.5, E, "trivial", ""), 4: (2, E, "trivial", ""), 5: (2, E, "trivial", ""),
  6: (7/3, E, "David Cantrell", "August 2002"), 7: (2.5, E, "Erich Friedman", "1999"), 8: (8/3, E, "David Cantrell", "August 2002"), 9: (3, E, "trivial", ""), 10: (3, E, "trivial", ""),
  11: (3.25, E, "Erich Friedman", "1999"), 12: (10/3, E, "Erich Friedman", "1999"), 13: (3.5, E, "Erich Friedman", "1999"), 14: (11/3, E, "David Cantrell", "August 2002"),
  15: (3.75, E, "Erich Friedman", "1999"), 16: (4, E, "trivial", ""), 17: (4, E, "trivial", ""), 18: (4.2, E, "Changrui Yao", "December 2026"), 19: (4.25, E, "Changrui Yao", "December 2026"),
  20: (4.4, E, "Changrui Yao", "December 2026"), 21: (4.5, E, "Changrui Yao", "December 2026"), 22: (4.6, E, "Changrui Yao", "December 2026"), 23: (4.75, E, "Changrui Yao", "December 2026"), 24: (4.8, E, "Changrui Yao", "December 2026")},
 "tri-square": {1: (2*r3-3, E, "trivial", ""), 2: (r3-1, E, "David Cantrell", "August 2002"), 3: (4*r3-6, E, "David Cantrell", "August 2002"), 4: ((3*r3-3)/2, E, "Erich Friedman", "August 2002"),
  5: ((15*r3-21)/4, E, "David Cantrell", "July 2005"), 6: ((107*r3-85)/71, E, "Maurizio Morandi", "April 2009"), 7: ((7*r3-6)/4, E, "Maurizio Morandi", "April 2009"),
  8: ((12-5*r3)/2, E, "Maurizio Morandi", "April 2009"), 9: ((139-69*r3)/11, E, "Maurizio Morandi", "April 2009"), 10: (*d(1.88870,5), "Abdulfayyod Mukhamedov", "September 2026"),
  11: (*d(1.98371,5), "Abdulfayyod Mukhamedov", "September 2026"), 12: ((7*r3+15)/13, E, "Maurizio Morandi", "April 2009"), 13: (*d(2.18062,5), "Wei-Hong Lee", "December 2026"),
  14: ((125*r3-141)/33, E, "Wei-Hong Lee", "December 2026"), 15: (*d(2.35480,5), "Wei-Hong Lee", "December 2026"), 16: ((11876*r3-13879)/2724, E, "Wei-Hong Lee", "December 2026"),
  17: ((29*r3-35)/6, E, "Wei-Hong Lee", "December 2026"), 18: (*d(2.61640,5), "Wei-Hong Lee", "December 2026")},
}
# squares covering squares: the page lists the area
def a(v, digits=None):
    return (math.sqrt(v), E if digits is None else math.sqrt(v + 10.0 ** -digits) - math.sqrt(v))
S = {3: (*a(.5+math.sqrt(5)/2), "Dudeney", "1931"), 7: (*a(11/4+3/r2), "Trevor Green", "September 2000"), 8: (*a(3+2*r2), "Trevor Green", "September 2000"),
 12: (*a(9.09558,5), "Abdulfayyod Mukhamedov", "September 2026"), 13: (*a(5.5+3*r2), "David Paterson", "July 2002"), 14: (*a(10.86482,5), "Abdulfayyod Mukhamedov", "September 2026"),
 15: (*a(11.84721,5), "Ryan Chi", "September 2026"), 21: (*a(8.5+6*r2), "David Paterson", "July 2002"), 22: (*a(17.821,3), "David Cantrell", "August 2002"),
 23: (*a(19.02461,5), "Abdulfayyod Mukhamedov", "September 2026"), 24: (*a(20.008,3), "Maurizio Morandi", "October 2010"), 31: (*a(25.527,3), "David Paterson", "September 2002"),
 32: (*a(83/4+9/r2), "David Paterson", "September 2002"), 33: (*a(27.988,3), "Maurizio Morandi", "October 2010"), 34: (*a(18+8*r2), "David Paterson", "September 2002"),
 35: (*a(30.29821,5), "Ryan Chi and d/dx", "September 2026"), 43: (*a(36.608,3), "David Paterson", "September 2002"), 44: (*a(20.5+12*r2), "David Paterson", "September 2002"),
 45: (*a(39.042,3), "David Paterson", "September 2002"), 46: (*a(39.77036,5), "Ryan Chi and d/dx", "September 2026"), 47: (*a(41.34484,5), "Ryan Chi and d/dx", "September 2026"),
 48: (*a(42.69367,5), "Ryan Chi and d/dx", "September 2026")}
for n in range(1, 50):
    if n not in S: S[n] = (float(math.isqrt(n)), E, "trivial", "")
tables["square-square"] = dict(sorted(S.items()))
codes = {"tri-circle": (3, 0), "square-triangle": (4, 3), "square-circle": (4, 0), "tri-triangle": (3, 3), "tri-square": (3, 4), "square-square": (4, 4)}
out = {k: {"shape": codes[k][0], "container": codes[k][1], "records": {str(n): {"value": v[0], "slack": v[1], "by": v[2], "date": v[3]} for n, v in t.items()}} for k, t in tables.items()}
json.dump(out, open("data/published.json", "w"), indent=1)
for k, t in tables.items(): print(k, len(t), "entries;", "monotone" if all(t[a][0] <= t[b][0] + 1e-9 for a, b in zip(sorted(t), sorted(t)[1:])) else "NOT MONOTONE")
# the expressions must agree with the decimals printed on the page
chk = {("tri-circle",3):.521,("tri-circle",4):.620,("tri-circle",5):.724,("tri-circle",8):.969,("tri-circle",10):1.088,("tri-circle",13):1.254,("square-triangle",1):1.03527,("square-triangle",4):2.30940,
 ("tri-square",1):.464,("tri-square",2):.732,("tri-square",3):.928,("tri-square",4):1.098,("tri-square",5):1.245,("tri-square",6):1.413,("tri-square",7):1.531,("tri-square",8):1.669,("tri-square",9):1.771,("tri-square",12):2.086,("tri-square",14):2.28807,("tri-square",16):2.45625,("tri-square",17):2.53824,
 ("tri-square",13):(1441701-332351*r3)/397158,("tri-square",15):(111*r3-164)/12,("tri-square",18):(2543*r3-3447)/366}
for (k,n),v in chk.items():
    p=tables[k][n][0]; print(f"{k:16s} n={n:2d} used {p:.6f} page {v:.6f} {'ok' if abs(p-v)<1.01e-3 else '<<<<'}")
