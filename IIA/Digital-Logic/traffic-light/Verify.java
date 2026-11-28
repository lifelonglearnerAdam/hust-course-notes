import com.cburch.logisim.circuit.Circuit;
import com.cburch.logisim.circuit.CircuitState;
import com.cburch.logisim.comp.Component;
import com.cburch.logisim.comp.ComponentDrawContext;
import com.cburch.logisim.data.Value;
import com.cburch.logisim.file.Loader;
import com.cburch.logisim.file.LogisimFile;
import com.cburch.logisim.instance.StdAttr;
import com.cburch.logisim.proj.Project;
import com.cburch.logisim.std.wiring.Pin;
import java.awt.Canvas;
import java.awt.Color;
import java.awt.RenderingHints;
import java.awt.image.BufferedImage;
import javax.imageio.ImageIO;
import java.io.File;
import java.util.*;

// java -Djava.awt.headless=true -cp <Logisim 2.15 JAR> Verify.java <circuit> [render directory]
class Verify {
    static final int I=0, M=1, S=2, E=3;
    static final int[] SEG={0x3f,6,0x5b,0x4f,0x66,0x6d,0x7d,7,0x7f,0x6f};
    static final String[] ROADS={"IDLE","MAIN","SIDE","EMERGENCY"};
    static Project project; static LogisimFile file; static File images; static int checks,halfTicks;
    static void eq(String what,int actual,int expected){checks++;if(actual!=expected)throw new AssertionError(what+": got "+actual+", expected "+expected);}
    static int val(String name,Value v){if(!v.isFullyDefined())throw new AssertionError(name+" is undefined: "+v);return v.toIntValue();}
    static int bcd(int n){return 16*(n/10)+n%10;}
    static boolean tail(int n){return n>=1&&n<=3;}
    static class Board {
        final Circuit c; final CircuitState s; final Map<String,Component> pins=new HashMap<>(),nets=new HashMap<>(); final List<Component> leds=new ArrayList<>(),digits=new ArrayList<>();
        Board(String name){c=file.getCircuit(name);s=new CircuitState(project,c);for(var p:c.getNonWires()){
            String type=p.getFactory().getName();switch(type){case "Pin", "Tunnel" -> (type.equals("Pin")?pins:nets).put(p.getAttributeSet().getValue(StdAttr.LABEL),p);case "LED" -> leds.add(p);case "7-Segment Display" -> digits.add(p);}
        }var order=Comparator.comparingInt((Component p)->p.getLocation().getX()).thenComparingInt(p->p.getLocation().getY());leds.sort(order);digits.sort(order);prop();}
        void set(String name,int v){var p=pins.get(name);Pin.FACTORY.setValue(s.getInstanceState(p),Value.createKnown(p.getEnd(0).getWidth(),v));s.markComponentAsDirty(p);}
        int read(String name){return val(name,Pin.FACTORY.getValue(s.getInstanceState(pins.get(name))));}
        int net(String name){return val(name,s.getValue(nets.get(name).getLocation()));}
        void prop(){s.getPropagator().propagate();if(s.getPropagator().isOscillating())throw new AssertionError("Oscillation in "+c.getName());}
        void cycle(){set("CLK",0);prop();set("CLK",1);prop();set("CLK",0);prop();}
        void paint(String name)throws Exception{if(images==null)return;var b=c.getBounds();int w=b.getX()+b.getWidth()+25,h=b.getY()+b.getHeight()+25;var img=new BufferedImage(2*w,2*h,BufferedImage.TYPE_INT_RGB);var g=img.createGraphics();g.scale(2,2);g.setColor(Color.WHITE);g.fillRect(0,0,w,h);g.setColor(Color.BLACK);g.setRenderingHint(RenderingHints.KEY_ANTIALIASING,RenderingHints.VALUE_ANTIALIAS_ON);g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING,RenderingHints.VALUE_TEXT_ANTIALIAS_ON);var ctx=new ComponentDrawContext(new Canvas(),c,s,g,g);ctx.setShowState(true);ctx.setShowColor(true);c.draw(ctx,Collections.emptySet());g.dispose();ImageIO.write(img,"png",new File(images,name+".png"));}
    }
    // Reference rules are expressed in terms of a grant, independent of the circuit's control nets.
    static int next(int q,boolean mr,boolean sr,boolean emergency,boolean last){
        if(q==E)return emergency?E:M;
        if(emergency && (q!=S || last))return E;
        if((q==M || q==S) && !last)return q;
        if(mr&&sr)return q==M?S:M;
        return mr?M:(sr?S:I);
    }
    static int initial(int q,boolean peak){return switch(q){case I->0;case M->peak?30:15;case S->15;default->99;};}
    // Physical LEDs: main red, yellow, green, then side red, yellow, green.
    static int lights(int q,boolean yellow,int clk){int f=1-clk;return switch(q){case I -> 2*f+16*f;case E -> 4+8;case M -> 8+(yellow?2*f:4);default -> 1+(yellow?16*f:32);};}
    static void modules(){
        for(var c:file.getCircuits()){var widths=c.getWidthIncompatibilityData();eq(c.getName()+" width conflicts",widths==null?0:widths.size(),0);}
        var logic=new Board("NextPhase"); for(int q=0;q<4;q++)for(int bits=0;bits<16;bits++){
            String[] names={"MR","SR","Online","LAST"};logic.set("Q",q);for(int i=0;i<4;i++)logic.set(names[i],bits>>i&1);logic.prop();eq("next",logic.read("N"),next(q,(bits&1)!=0,(bits&2)!=0,(bits&4)!=0,(bits&8)!=0));
        }System.out.println("PASS NextPhase: 4 grants x 16 input combinations = 64");
        var time=new Board("SecondsBCD");for(int n=0;n<100;n++)for(int up=0;up<2;up++){
            time.set("PRESET",bcd(n));time.set("UP",up);time.set("EN",1);time.set("LOAD",1);time.cycle();eq("load",time.read("BCD"),bcd(n));eq("LAST",time.read("LAST"),n==1?1:0);eq("TAIL",time.read("TAIL"),tail(n)?1:0);
            time.set("LOAD",0);time.set("EN",0);time.cycle();eq("hold",time.read("BCD"),bcd(n));time.set("EN",1);time.cycle();eq("step",time.read("BCD"),bcd((n+(up==1?1:99))%100));
        }System.out.println("PASS SecondsBCD: all 100 decimal values, both directions; TAIL only at 01/02/03, LAST only at 01");
        var lamps=new Board("PhaseOutputs");String[] names={"MRd","MY","MG","SRd","SY","SG"};for(int q=0;q<4;q++)for(int t=0;t<2;t++)for(int ck=0;ck<2;ck++){
            lamps.set("STATE",q);lamps.set("TAIL",t);lamps.set("CLK",ck);lamps.prop();for(int i=0;i<6;i++)eq(names[i],lamps.read(names[i]),lights(q,t==1,ck)>>i&1);eq("run",lamps.read("RUN"),q==M||q==S?1:0);
        }System.out.println("PASS PhaseOutputs: 4 grants x 2 tail values x 2 clock levels, all six physical lamp assignments");
        var driver=new Board("SegmentDriver");int[] index={-1,2,3,4,1,0,5,6};for(int n=0;n<16;n++)for(int h=0;h<2;h++){
            driver.set("DIG",n);driver.set("HIDE0",h);driver.prop();int word=0,segments=n>=10||n==0&&h==1?0:SEG[n];for(int i=1;i<8;i++)word|=(segments>>index[i]&1)<<i;eq("segment map",driver.read("TOP")*16+driver.read("BOT"),word);
        }System.out.println("PASS SegmentDriver: 16 value codes x 2 leading-zero choices");
    }
    static class Run extends Board {
        int q=I,t=0,elapsed; boolean peak,mr,sr,o;
        Run(){super("main");eq("LED count",leds.size(),6);eq("display count",digits.size(),2);check();}
        void inputs(int h,int m,int r,int e){peak=h!=0;mr=m!=0;sr=r!=0;o=e!=0;set("H",h);set("MR",m);set("SR",r);set("Online",e);prop();check();}
        boolean active(){return q==M||q==S;}
        void check(){int clk=net("CLK"),n=next(q,mr,sr,o,t==1);eq("grant at edge "+elapsed,net("STATE"),q);eq("BCD at edge "+elapsed,net("BCD"),bcd(t));eq("TAIL",net("TAIL"),tail(t)?1:0);eq("LAST",net("LAST"),t==1?1:0);eq("PRESET",net("PRESET"),bcd(initial(n,peak)));eq("LOAD",net("LOAD"),n!=q || (active()&&t==1)?1:0);
            int lamp=lights(q,tail(t),clk);for(int i=0;i<6;i++)eq("physical LED "+i,val("LED",s.getInstanceState(leds.get(i)).getPort(0)),lamp>>i&1);
            for(int d=0;d<2;d++){int dn=d==0?t/10:t%10;int word=(d==0&&dn==0)?0:SEG[dn];var st=s.getInstanceState(digits.get(d));for(int bit=0;bit<8;bit++)eq("physical segment",val("digit",st.getPort(bit)),word>>bit&1);}
        }
        void half(){int prev=net("CLK");s.getPropagator().tick();prop();int clk=net("CLK");eq("clock edge",clk,1-prev);if(clk==1){int n=next(q,mr,sr,o,t==1);if(n!=q||active()&&t==1)t=initial(n,peak);else if(active())t--;q=n;elapsed++;}check();halfTicks++;}
        void seconds(int n){for(int i=0;i<n*2;i++)half();}
        void at(String msg,int state,int secs){eq(msg+" grant",q,state);eq(msg+" time",t,secs);System.out.printf("  %3d  %-9s  %02d  LOAD=%d  %s%n",elapsed,ROADS[q],t,net("LOAD"),msg);}
    }
    static void system()throws Exception{
        Run a=new Run();a.at("power on",I,0);a.inputs(0,1,1,0);a.seconds(1);a.at("both request; normal main grant",M,15);a.paint("main15");
        a.seconds(11);a.at("last green second; no reload",M,4);a.paint("green04");a.seconds(1);a.at("yellow selected; only decremented",M,3);a.paint("yellow03");a.seconds(2);a.at("end of main yellow",M,1);a.seconds(1);a.at("alternate to side",S,15);a.seconds(15);a.at("alternate back to main",M,15);
        Run b=new Run();b.inputs(1,1,0,0);b.seconds(1);b.at("peak main grant",M,30);b.paint("main30");b.inputs(0,1,0,0);b.seconds(26);b.at("H changed; still full original round",M,4);b.seconds(1);b.at("peak 4 -> 3 without LOAD",M,3);b.seconds(3);b.at("same road regranted with new H",M,15);b.inputs(1,1,0,0);b.seconds(15);b.at("same road regranted at peak",M,30);b.inputs(1,0,0,0);b.seconds(30);b.at("no requests; idle",I,0);
        Run c=new Run();c.inputs(1,0,1,0);c.seconds(1);c.at("side at peak is still 15",S,15);c.seconds(15);c.at("side-only renewal even with same Q",S,15);c.inputs(1,0,1,1);c.seconds(11);c.at("no early emergency from side green",S,4);c.seconds(1);c.at("side yellow begins by decrement",S,3);c.seconds(2);c.at("last side yellow second",S,1);c.seconds(1);c.at("emergency admitted after 01",E,99);c.seconds(3);c.at("99 stays fixed",E,99);c.paint("emergency");c.inputs(1,0,0,0);c.seconds(1);c.at("exit emergency ignores requests / peak",M,30);c.inputs(1,0,0,1);c.seconds(1);c.at("emergency interrupts main green",E,99);c.inputs(0,0,0,0);c.seconds(1);c.at("exit emergency / nonpeak",M,15);c.seconds(12);c.at("ordinary yellow",M,3);c.inputs(0,0,0,1);c.seconds(1);c.at("emergency interrupts main yellow",E,99);
        Run d=new Run();d.inputs(0,0,0,1);d.seconds(1);d.at("direct emergency at idle",E,99);
        Run e=new Run();e.inputs(0,0,1,0);e.seconds(1);e.inputs(0,0,1,1);e.seconds(14);e.inputs(0,0,1,0);e.seconds(1);e.at("withdrawn before boundary; repeat side",S,15);
        Run f=new Run();Random random=new Random(141);for(int i=0;i<400;i++){if(i%7==0)f.inputs(random.nextInt(2),random.nextInt(2),random.nextInt(2),random.nextInt(2));f.seconds(1);}System.out.println("PASS main: directed continuous 30/15 sequences and 400 s changing inputs, read physical LEDs and both displays at every half tick");
    }
    public static void main(String[] args){try{file=new Loader(null).openLogisimFile(new File(args[0]));String msg=file.getMessage();if(msg!=null)throw new AssertionError("Loading: "+msg);project=new Project(file);if(args.length>1){images=new File(args[1]);images.mkdirs();}modules();system();System.out.printf("VERIFIED: %,d checks; %,d physical half ticks. Local Logisim 2.15 only, not Educoder.%n",checks,halfTicks);System.exit(0);}catch(Throwable e){e.printStackTrace();System.exit(1);}}
}
