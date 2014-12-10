package gui;

import java.awt.Graphics;
import java.awt.Point;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

import javax.swing.JComponent;

import util.Align;

/**
 * GlassPane of CouplingGui. Connection lines are drawn on this.
 */
public class ConnectionsGlassPane extends JComponent {

	private static final long serialVersionUID = -44283032161666229L;

	/** list of arrows drawn on top of GUI */
	private final List<Arrow> arrows = new ArrayList<Arrow>();
	
	/** Local reference to CouplingGui (Grandparent) for quick access */
	private CouplingGui gui;
	
	public boolean isEmpty() {
		return (arrows.isEmpty());
	}
	
	public void drawArrow(Align sourceAlign, Align align, int sourceIndex, int destIndex) {
		arrows.add(new Arrow(sourceAlign, sourceIndex, destIndex));
		repaint();
	}
	
	//TODO: Probably no, but to make sure: check with Rene whether it is possible having two coupling for
	// the same transient: one in, other out. If yes we can not delete arrow this way
	public void removeArrowForTransient(Align align, int index) {
		Iterator<Arrow> iterator = arrows.iterator();
		while (iterator.hasNext()) {
			if (iterator.next().destIndex == index || iterator.next().sourceIndex == index) {
				iterator.remove();
				break;
			}
		}
		repaint();
	}
	
	public void removeAll() {
		arrows.clear();
		repaint();
	}

	/* (non-Javadoc)
	 * @see javax.swing.JComponent#paintComponent(java.awt.Graphics)
	 */
	@Override
	protected void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
		
		//for future quick access
		if (gui == null) {
			gui = (CouplingGui) getParent().getParent();
		}
		
        for (final Arrow a : arrows) {
        	
        	boolean arrowVisible = false;
        	
    		arrowVisible = gui.getComponentPanel(a.sourceAlign).isCheckBoxVisible(a.sourceIndex);
    		arrowVisible = arrowVisible && gui.getComponentPanel(a.sourceAlign.getOther()).
    				isCheckBoxVisible(a.destIndex);
        	
        	if (arrowVisible) {
        		a.updateCoordinates();
        		a.paint(graphics);
        	}
        }
	}
	
	protected class Arrow {
		
		protected Align sourceAlign;
		protected int sourceIndex;
		protected int destIndex;
		
		// line
		private Point sourcePos;
		private Point destPos;
		
		// coordinates of left and right blades of arrow's head
		private int lbX;
		private int lbY;
		private int rbX;
		private int rbY;
		
		public Arrow(Align sourceAlign, int sourceIndex, int destIndex) {
			this.sourceAlign = sourceAlign;
	        this.sourceIndex = sourceIndex;
	        this.destIndex = destIndex;
	    }
		
	    public void updateCoordinates() {
	    	sourcePos = gui.getComponentPanel(sourceAlign).
	    			getRelativeCheckBoxArrowPosition(sourceIndex, ConnectionsGlassPane.this);
			destPos = gui.getComponentPanel(sourceAlign.getOther()).
					getRelativeCheckBoxArrowPosition(destIndex, ConnectionsGlassPane.this);
		}

		public void paint(Graphics g) {
	    	//drawing the body
	    	g.drawLine(sourcePos.x, sourcePos.y, destPos.x, destPos.y);
	    	
	    	
	    	
	    	//drawing the head
	    	paintHead(g);
	    }
	    
	    public void paintHead(Graphics g) {};
	}
}
