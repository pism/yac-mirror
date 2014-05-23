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

	/** list of arrows drawn on top of GUI */
	private final List<Arrow> arrows = new ArrayList<Arrow>();
	
	/** @return true if no arrows exist */
	public boolean isEmpty() {
		return (arrows.isEmpty());
	}
	
	/**
	 * Adds an arrow to the GlassPane that points to the left.
	 * 
	 * @param x1	x coordinate of first point
	 * @param y1	y coordinate of first point
	 * @param x2	x coordinate of second point
	 * @param y2	y coordinate of second point
	 */
	public void addArrowLeft(int x1, int y1, int x2, int y2) {
		arrows.add(new ArrowRight(x1, y1, x2, y2));
		this.repaint();
	}
	
	/**
	 * Adds an arrow to the GlassPane that points to the right.
	 * 
	 * @param x1	x coordinate of first point
	 * @param y1	y coordinate of first point
	 * @param x2	x coordinate of second point
	 * @param y2	y coordinate of second point
	 */
	public void addArrowRight(int x1, int y1, int x2, int y2) {
		arrows.add(new ArrowLeft(x1, y1, x2, y2));
		this.repaint();
	}
	
	/**
	 * If an arrow starts or ends at this point, remove it from the GlassPane.
	 * 
	 * @param x	coordinate of point
	 * @param y coordinate of point
	 */
	public void removeArrowsAt(int x, int y) {
		Iterator<Arrow> iterator = arrows.iterator();
		while (iterator.hasNext()) {
			if (iterator.next().hasPoint(x, y)) {
				iterator.remove();
			}
		}
		this.repaint();
	}
	
	public void removeAll() {
		super.removeAll();
		arrows.clear();
		this.repaint();
	}

	/**
	 * Paint GlassPane with all specified arrows.
	 */
	/* (non-Javadoc)
	 * @see javax.swing.JComponent#paintComponent(java.awt.Graphics)
	 */
	@Override
	protected void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
        for (final Arrow a : arrows) {
        	a.paint(graphics);
        }
	}
	
	/**
	 * Abstract class representing an arrow on the GlassPane.
	 */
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
		
		/**
		 * @param x1	x coordinate of first point
		 * @param y1	y coordinate of first point
		 * @param x2	x coordinate of second point
		 * @param y2	y coordinate of second point
		 */
		public Arrow(int x1, int y1, int x2, int y2) {
	        this.x1 = x1;
	        this.x2 = x2;
	        this.y1 = y1;
	        this.y2 = y2;
	    }
		
		/**
	     * Draw line and head.
	     */
	    public abstract void paint(Graphics g);
	    
	    /**
	     * @param x coordinate of point
	     * @param y coordinate of point
	     * @return true if position is end or start point of this arrow
	     */
	    public boolean hasPoint(int x, int y) {
	    	if ((x1 == x && y1 == y) || (x2 == x && y2 == y)) {
	    		return true;
	    	}
	    	return false;
	    }
	}
	
	/**
	 * Arrow that points to the right.
	 */
	public class ArrowRight extends Arrow {

		/**
		 * @param x1	x coordinate of first point
		 * @param y1	y coordinate of first point
		 * @param x2	x coordinate of second point
		 * @param y2	y coordinate of second point
		 */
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
	
	/**
	 * Arrow that points to the left.
	 */
	public class ArrowLeft extends Arrow {

		/**
		 * @param x1	x coordinate of first point
		 * @param y1	y coordinate of first point
		 * @param x2	x coordinate of second point
		 * @param y2	y coordinate of second point
		 */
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
