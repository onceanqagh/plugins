import re
s=''.join(open(f'/home/claude/brick-native/app{n}.inc').read() for n in ('1','2','2b','3','4'))
s=s.replace("(float[]){0,0,7,12,-12,5}[ri(6)]","pick({0,0,7,12,-12,5})").replace("(float[]){1,2,3,4,.5f}[ri(5)]","pick({1,2,3,4,.5f})").replace("(float[]){1,2,3,4}[ri(4)]","pick({1,2,3,4})")
s=s.replace("static void randomize(){","static float pick(std::initializer_list<float> l){return *(l.begin()+ri((int)l.size()));}\nstatic void randomize(){")
s=re.sub(r'(\\x[0-9a-fA-F]{2})',r'\1""',s)
open('/home/claude/brick-native/ultrasympl_brick.cpp','w').write(s)
