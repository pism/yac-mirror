package gui;

import java.awt.Graphics;
import java.util.ArrayList;

import javax.swing.JPanel;

public class ConnectionsPanel extends JPanel {

	private static final long serialVersionUID = 1147795614093016195L;
	
	private final ArrayList<Line> lines = new ArrayList<Line>();
	
	public void addLine(int x1, int y1, int x2, int y2) {
        this.lines.add(new Line(x1, y1, x2, y2));
//        repaint();
//        validate();
    }

	@Override
    public void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
        for(final Line l : lines) {
            l.paint(graphics);
        }
    }
	
	public static class Line {
		
	    public final int x1;
	    public final int x2;
	    public final int y1;
	    public final int y2;
	    
	    public Line(int x1, int y1, int x2, int y2) {
	        this.x1 = x1;
	        this.x2 = x2;
	        this.y1 = y1;
	        this.y2 = y2;
	    }
	    
	    public void paint(Graphics g) {
	        g.drawLine(x1, y1, x2, y2);
	    }
	}
}
