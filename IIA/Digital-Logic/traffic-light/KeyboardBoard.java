import com.cburch.logisim.Main;
import com.cburch.logisim.circuit.CircuitState;
import com.cburch.logisim.comp.Component;
import com.cburch.logisim.data.Value;
import com.cburch.logisim.gui.main.Frame;
import com.cburch.logisim.instance.StdAttr;
import com.cburch.logisim.proj.Project;
import com.cburch.logisim.proj.Projects;
import com.cburch.logisim.std.wiring.Pin;
import java.awt.BorderLayout;
import java.awt.Color;
import java.awt.Container;
import java.awt.EventQueue;
import java.awt.Font;
import java.awt.KeyboardFocusManager;
import java.awt.event.KeyEvent;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import javax.swing.*;
import javax.swing.text.JTextComponent;

/** Keyboard-only front panel for the course's Linux Logisim, using its real pins and clock. */
class KeyboardBoard {
    private static final String[] INPUTS = {"H", "MR", "SR", "Online"};
    private final Properties text;
    private final Project project;
    private final Frame frame;
    private final Map<String, Component> pins = new HashMap<>(), nets = new HashMap<>();
    private final Set<Integer> held = new HashSet<>();
    private final JLabel status = new JLabel(" ", SwingConstants.CENTER);

    KeyboardBoard(Project project, Properties text) {
        this.project = project;
        this.frame = project.getFrame();
        this.text = text;
        project.setCurrentCircuit(project.getLogisimFile().getMainCircuit());
        for (var c : project.getCurrentCircuit().getNonWires()) {
            if (c.getFactory() == Pin.FACTORY) pins.put(c.getAttributeSet().getValue(StdAttr.LABEL), c);
            if (c.getFactory().getName().equals("Tunnel")) nets.put(c.getAttributeSet().getValue(StdAttr.LABEL), c);
        }
        if (!pins.keySet().containsAll(java.util.List.of(INPUTS)) || !nets.keySet().containsAll(java.util.List.of("BCD", "STATE", "TAIL")))
            throw new IllegalArgumentException("Not the traffic-light main circuit");
        var legend = new JLabel(text.getProperty("keys"), SwingConstants.CENTER);
        legend.setFont(new Font(Font.DIALOG, Font.PLAIN, 17));
        status.setFont(new Font(Font.DIALOG, Font.BOLD, 20));
        status.setForeground(new Color(22, 79, 86));
        var footer = new JPanel(new java.awt.GridLayout(2, 1));
        footer.setBorder(BorderFactory.createEmptyBorder(4, 6, 6, 6));
        footer.add(status); footer.add(legend);
        Container old = frame.getContentPane();
        var outer = new JPanel(new BorderLayout()); frame.setContentPane(outer);
        outer.add(old, BorderLayout.CENTER); outer.add(footer, BorderLayout.SOUTH);
        frame.setExtendedState(frame.getExtendedState() | java.awt.Frame.MAXIMIZED_BOTH);
        frame.setTitle(text.getProperty("title")); frame.validate();
        var sim = project.getSimulator(); sim.setIsTicking(false); sim.setIsRunning(true); sim.setTickFrequency(2.0);
        var focus = KeyboardFocusManager.getCurrentKeyboardFocusManager();
        focus.addKeyEventDispatcher(e -> {
            int key = e.getKeyCode();
            if (e.getID() == KeyEvent.KEY_RELEASED) { held.remove(key); return false; }
            if (e.getID() != KeyEvent.KEY_PRESSED || focus.getActiveWindow() != frame || !inMain()
                    || e.getModifiersEx() != 0 || focus.getFocusOwner() instanceof JTextComponent
                    || MenuSelectionManager.defaultManager().getSelectedPath().length != 0) return false;
            int i = key >= KeyEvent.VK_NUMPAD1 && key <= KeyEvent.VK_NUMPAD4 ? key - KeyEvent.VK_NUMPAD1 : key - KeyEvent.VK_1;
            if ((i < 0 || i > 3) && key != KeyEvent.VK_SPACE && key != KeyEvent.VK_HOME) return false;
            if (held.add(key)) {
                if (key == KeyEvent.VK_SPACE) sim.setIsTicking(!sim.isTicking());
                else if (key == KeyEvent.VK_HOME) fit();
                else toggle(INPUTS[i]);
                refresh();
            }
            e.consume(); return true;
        });
        frame.addWindowFocusListener(new java.awt.event.WindowAdapter() {
            public void windowLostFocus(java.awt.event.WindowEvent e) { held.clear(); }
        });
        var refreshTimer = new Timer(200, e -> { if (frame.isDisplayable()) refresh(); else ((Timer)e.getSource()).stop(); });
        refreshTimer.start();
        once(400, () -> {
            fit(); frame.getCanvas().requestFocusInWindow();
            if (inMain()) { toggle("MR"); once(230, () -> { if (inMain() && !sim.isTicking()) sim.tick(); }); }
        });
        once(1100, () -> { fit(); refresh(); System.out.println("Board view: " + frame.getCanvas().getZoomFactor() + " | " + status.getText()); });
    }
    private boolean inMain() { return project.getCurrentCircuit() == project.getLogisimFile().getMainCircuit(); }
    private void toggle(String name) {
        var state = project.getCircuitState(); var c = pins.get(name); var is = state.getInstanceState(c);
        Pin.FACTORY.setValue(is, Value.TRUE.equals(Pin.FACTORY.getValue(is)) ? Value.FALSE : Value.TRUE);
        state.markComponentAsDirty(c); project.getSimulator().requestPropagate();
    }
    private void fit() {
        var c = frame.getCanvas(); c.autoZoomCenter(); c.repaint();
    }
    private void refresh() {
        if (!inMain()) { status.setText(text.getProperty("other")); return; }
        CircuitState s = project.getCircuitState(); Value time = s.getValue(nets.get("BCD").getLocation()), phase = s.getValue(nets.get("STATE").getLocation());
        if (!time.isFullyDefined() || !phase.isFullyDefined()) return;
        int v = time.toIntValue(), seconds = 10 * (v >>> 4) + (v & 15);
        int grant = phase.toIntValue();
        Value tail = s.getValue(nets.get("TAIL").getLocation());
        if (!tail.isFullyDefined()) return;
        String key = "phase" + grant + ((grant == 1 || grant == 2) && tail.equals(Value.TRUE) ? "tail" : "");
        status.setText(String.format(text.getProperty("status"), text.getProperty(project.getSimulator().isTicking() ? "running" : "paused"), text.getProperty(key), seconds));
    }
    private static void once(int ms, Runnable action) { var timer = new Timer(ms, e -> action.run()); timer.setRepeats(false); timer.start(); }
    public static void main(String[] args) throws Exception {
        var file = Path.of(args[0]).toRealPath().toFile(); Properties text = new Properties();
        try (var r = Files.newBufferedReader(Path.of(args[1]))) { text.load(r); }
        Main.main(new String[]{"-locale", "cn", "-nosplash", file.toString()});
        EventQueue.invokeLater(() -> {
            var wait = new Timer(160, e -> {
                var p = Projects.findProjectFor(file);
                if (p != null && p.getFrame() != null && p.getFrame().isShowing()) {
                    ((Timer)e.getSource()).stop(); new KeyboardBoard(p, text);
                }
            }); wait.start();
        });
    }
}
