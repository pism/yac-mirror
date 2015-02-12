package de.mpg.mpimet.yacgui.ui;

import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.Point;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

import javax.swing.JComponent;

import de.mpg.mpimet.yacgui.utils.Align;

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
	
	public void drawArrow(Align sourceAlign, Align align, int sourceIndex, int destIndex, boolean hasInterpolations) {
		Arrow arrow = new Arrow(sourceAlign, sourceIndex, destIndex);
		if (hasInterpolations) {
			arrow.setArrowColor(Color.GREEN);
		}
		arrows.add(arrow);
		repaint();
	}
	
	//TODO: Probably no, but to make sure: check with Rene whether it is possible having two coupling for
	// the same transient: one in, other out. If yes we can not delete arrow this way
	public void removeArrowForTransient(Align align, int index) {
		Iterator<Arrow> iterator = arrows.iterator();
		while (iterator.hasNext()) {
			Arrow arrow = iterator.next();
			if (arrow.destIndex == index || arrow.sourceIndex == index) {
				iterator.remove();
				break;
			}
		}
		repaint();
	}
	
	public void updateArrowColorForTransient(Align align, int index, Color color) {
		for (Arrow arrow : arrows) {
			if (arrow.destIndex == index || arrow.sourceIndex == index) {
				arrow.setArrowColor(color);
				break;
			}
		}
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
    		arrowVisible = arrowVisible && gui.getComponentPanel(a.sourceAlign.getOther()).isCheckBoxVisible(a.destIndex);
        	
        	if (arrowVisible) {
        		a.paint(graphics);
        	}
        }
	}
	
	protected class Arrow {
		
		private static final int BLADE_WIDTH = 12;
		private static final double BLADES_ANGLE = Math.PI/8;
		
		private static final int ARROW_STROKE_WIDTH = 5;
		
		protected Align sourceAlign;
		protected int sourceIndex;
		protected int destIndex;
		
		private Color color;
		
		// line
		private Point sourcePos;
		private Point destPos;
		
		// coordinates of left and right blades of arrow's head
		private Point lbPos;
		private Point rbPos;

		
		public Arrow(Align sourceAlign, int sourceIndex, int destIndex) {
			this(sourceAlign, sourceIndex, destIndex, Color.RED);
		}
		
		public Arrow(Align sourceAlign, int sourceIndex, int destIndex, Color color) {
			this.sourceAlign = sourceAlign;
	        this.sourceIndex = sourceIndex;
	        this.destIndex = destIndex;
	        this.color = color;
	    }
		
		public void paint(Graphics g) {
			
	    	//drawing the body
			sourcePos = gui.getComponentPanel(sourceAlign).
					getRelativeCheckBoxArrowPosition(sourceIndex, ConnectionsGlassPane.this);
			destPos = gui.getComponentPanel(sourceAlign.getOther()).
					getRelativeCheckBoxArrowPosition(destIndex, ConnectionsGlassPane.this);
			
			
			Graphics2D g2d = (Graphics2D) g;
			g2d.setStroke(new BasicStroke(ARROW_STROKE_WIDTH, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND));
			
			
			//draw body
			int ovalRadius = ARROW_STROKE_WIDTH * 2;
			g2d.setColor(color);
			g.fillOval(sourcePos.x - ovalRadius/2, sourcePos.y - ovalRadius/2, ovalRadius, ovalRadius);
	    	g.drawLine(sourcePos.x, sourcePos.y, destPos.x, destPos.y);
	    	
	    	//drawing the blades
	    	int dx = destPos.x - sourcePos.x;
	    	int dy = destPos.y - sourcePos.y;
	    	
	    	double angle = Math.atan((double)dy/ (sourceAlign == Align.LEFT ? dx : -dx));
	    	
	    	rbPos = new Point(destPos);
	    	rbPos.translate((int) ((sourceAlign == Align.LEFT ? -1 : 1) * BLADE_WIDTH * Math.cos(angle - BLADES_ANGLE)),
	    			(int) (-BLADE_WIDTH * Math.sin(angle - BLADES_ANGLE)));
	    	
	    	g.drawLine(destPos.x, destPos.y, rbPos.x, rbPos.y);
	    	
	    	lbPos = new Point(destPos);
	    	lbPos.translate((int) ((sourceAlign == Align.LEFT ? -1 : 1) * BLADE_WIDTH * Math.sin(Math.PI/2 - BLADES_ANGLE - angle)),
	    			(int) (-BLADE_WIDTH * Math.cos(Math.PI/2 - BLADES_ANGLE - angle)));
	    	
	    	g.drawLine(destPos.x, destPos.y, lbPos.x, lbPos.y);
	    }
		
		public void setArrowColor(Color color) {
			this.color = color;
		}
	}
}
