package gui;

import java.awt.Graphics;
import java.util.ArrayList;
import java.util.Iterator;

import javax.swing.JComponent;

public class ConnectionsGlassPane extends JComponent {

	private static final long serialVersionUID = -44283032161666229L;
	
	private final ArrayList<Line> lines = new ArrayList<Line>();
	
	public void addLine(int x1, int y1, int x2, int y2) {
        this.lines.add(new Line(x1, y1, x2, y2));
        this.repaint();
    }
	
	public void removeLinesAt(int x, int y) {
		Iterator<Line> iterator = lines.iterator();
		while (iterator.hasNext()) {
			if (iterator.next().hasPoint(x, y)) {
				iterator.remove();
			}
		}
		this.repaint();
	}

	protected void paintComponent(Graphics graphics) {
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
	    
	    public boolean hasPoint(int x, int y) {
	    	if ((x1 == x && y1 == y) || (x2 == x && y2 == y)) {
	    		return true;
	    	}
	    	return false;
	    }
	}
}
