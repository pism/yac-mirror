package gui;

import java.awt.Graphics;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

import javax.swing.JComponent;

/**
 * GlassPane of CouplingGui. Connection lines are drawn on this.
 */
public class ConnectionsGlassPane extends JComponent {

	private static final long serialVersionUID = -44283032161666229L;

	private final List<Line> lines = new ArrayList<Line>();
	private final List<Arrow> arrows = new ArrayList<Arrow>();
	
	public boolean isEmpty() {
		return (lines.isEmpty() && arrows.isEmpty());
	}
	
	/**
	 * Add line to GlassPane and draw it.
	 * 
	 * @param x1 x of first point
	 * @param y1 y of first point
	 * @param x2 x of second point
	 * @param y2 y of second point
	 */
	public void addLine(int x1, int y1, int x2, int y2) {
        this.lines.add(new Line(x1, y1, x2, y2));
        this.repaint();
    }
	
	public void addArrowLeft(int x1, int y1, int x2, int y2) {
		arrows.add(new ArrowRight(x1, y1, x2, y2));
		this.repaint();
	}
	
	public void addArrowRight(int x1, int y1, int x2, int y2) {
		arrows.add(new ArrowLeft(x1, y1, x2, y2));
		this.repaint();
	}
	
	/**
	 * @return all Lines on GlassPane
	 */
	public List<Line> getLines() {
		return lines;
	}
	
	/**
	 * If a line starts or ends at this point, remove it from GlassPane.
	 * 
	 * @param x of first or second point
	 * @param y of first or second point
	 */
	public void removeLinesAt(int x, int y) {
		Iterator<Line> iterator = lines.iterator();
		while (iterator.hasNext()) {
			if (iterator.next().hasPoint(x, y)) {
				iterator.remove();
			}
		}
		this.repaint();
	}

	/**
	 * Paint GlassPane with all specified lines.
	 */
	/* (non-Javadoc)
	 * @see javax.swing.JComponent#paintComponent(java.awt.Graphics)
	 */
	@Override
	protected void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
        for(final Line l : lines) {
            l.paint(graphics);
        }
        for (final Arrow a : arrows) {
        	a.paint(graphics);
        }
	}
	
	/**
	 * Representation of connection line on GlassPane.
	 */
	public static class Line {
		
	    public final int x1;
	    public final int x2;
	    public final int y1;
	    public final int y2;
	    
	    /**
	     * @param x1 x of first point
	     * @param y1 y of first point
	     * @param x2 x of second point
	     * @param y2 y of second point
	     */
	    public Line(int x1, int y1, int x2, int y2) {
	        this.x1 = x1;
	        this.x2 = x2;
	        this.y1 = y1;
	        this.y2 = y2;
	    }
	    
	    /**
	     * Draw this line.
	     */
	    public void paint(Graphics g) {
	        g.drawLine(x1, y1, x2, y2);
	    }
	    
	    /**
	     * @param x of start or end point
	     * @param y of start or end point
	     * @return true if position is end or start point of this line
	     */
	    public boolean hasPoint(int x, int y) {
	    	if ((x1 == x && y1 == y) || (x2 == x && y2 == y)) {
	    		return true;
	    	}
	    	return false;
	    }
	}
	
	public abstract class Arrow {
		
		// line
		protected int x1;
		protected int y1;
		protected int x2;		
		protected int y2;
		
		// arrow head
		protected int x3;
		protected int y3;
		protected int x4;
		protected int y4;
		
		public Arrow(int x1, int y1, int x2, int y2) {
	        this.x1 = x1;
	        this.x2 = x2;
	        this.y1 = y1;
	        this.y2 = y2;
	    }
		
		/**
	     * Draw line (1) and head (2, 3).
	     */
	    public abstract void paint(Graphics g);
	}
	
	public class ArrowRight extends Arrow {

		public ArrowRight(int x1, int y1, int x2, int y2) {
			super(x1, y1, x2, y2);
			
			// determine the angle of the arrow
			int tipX = x2 - x1;
			int tipY = y2 - y1;
			
			int c = tipY;
			int b = tipX;
			double a = Math.sqrt(Math.pow(b, 2) + Math.pow(c, 2));
			
			double theta = -Math.acos((Math.pow(a, 2) + Math.pow(b, 2) - Math.pow(c, 2)) / (2*a*b));
			
			// calculate angles of the head lines
			int dX = -5, dY = 3;
			int eX = -5, eY = -3;
			
			int dX_new = (int) (dX*Math.cos(theta) - dY*Math.sin(theta));
			int dY_new = (int) (dX*Math.sin(theta) + dY*Math.cos(theta));
			
			int eX_new = (int) (eX*Math.cos(theta) - eY*Math.sin(theta));
			int eY_new = (int) (eX*Math.sin(theta) + eY*Math.cos(theta));
			
			// assemble head
			x3 = x2 + dX_new;
			y3 = y2 + dY_new;
			x4 = x2 + eX_new;
			y4 = y2 + eY_new;
		}
		
		/**
	     * Draw line (1) and head (2, 3).
	     */
		@Override
	    public void paint(Graphics g) {
	        g.drawLine(x1, y1, x2, y2);
	        g.drawLine(x2, y2, x3, y3);
	        g.drawLine(x2, y2, x4, y4);
	    }
	}
	
	public class ArrowLeft extends Arrow {

		public ArrowLeft(int x1, int y1, int x2, int y2) {
			super(x1, y1, x2, y2);
			
			// determine the angle of the arrow
			int tipX = x2 - x1;
			int tipY = y2 - y1;

			int c = tipY;
			int b = tipX;
			double a = Math.sqrt(Math.pow(b, 2) + Math.pow(c, 2));

			double theta = -Math.acos((Math.pow(a, 2) + Math.pow(b, 2) - Math.pow(c, 2)) / (2 * a * b));

			// calculate angles of the head lines
			int dX = 5, dY = 3;
			int eX = 5, eY = -3;

			int dX_new = (int) (dX * Math.cos(theta) - dY * Math.sin(theta));
			int dY_new = (int) (dX * Math.sin(theta) + dY * Math.cos(theta));

			int eX_new = (int) (eX * Math.cos(theta) - eY * Math.sin(theta));
			int eY_new = (int) (eX * Math.sin(theta) + eY * Math.cos(theta));

			// assemble head
			x3 = x1 + dX_new;
			y3 = y1 + dY_new;
			x4 = x1 + eX_new;
			y4 = y1 + eY_new;
		}	
		
		/**
	     * Draw line (1) and head (2, 3).
	     */
		@Override
	    public void paint(Graphics g) {
	        g.drawLine(x1, y1, x2, y2);
	        g.drawLine(x1, y1, x3, y3);
	        g.drawLine(x1, y1, x4, y4);
	    }
	}
}
