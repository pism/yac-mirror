package gui.dialog.tabpanel;

import gui.dialog.collector.Collector;
import gui.dialog.tabpanel.InterpolationOptionPanel.InterpolationOptionListener;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.List;

import javax.swing.BoxLayout;
import javax.swing.ButtonGroup;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JRadioButton;
import javax.swing.border.EmptyBorder;

import model.Connection;
import model.Model.DataCollection;
import util.Align;
import xml.Interpolation.AbstractInterpolation;
import controller.GuiController;

public class InterpolationTabPanel extends TabPanel implements InterpolationOptionListener {

	private static final long serialVersionUID = -7108123285574614990L;

	private static final String TITLE_INTERPOLATION = "Interpolation";
	private static final String LABEL_USE_SOURCE_MASK = "Use source mask: ";
	private static final String LABEL_USE_TARGET_MASK = "Use target mask: ";

	private JPanel interpolationOptionsPanel;
	//TODO: change similar names to more sensible
	private List<InterpolationOptionPanel> interpolationOptionPanels = 
			new ArrayList<InterpolationOptionPanel>();
	
	private String componentNameLeft;
	private String componentNameRight;
	
	private int interpolations = 0;

	private JCheckBox useSourceMaskCheckBox;
	private JCheckBox useTargetMaskCheckBox;

	public InterpolationTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName, String gridNameLeft,
			String gridNameRight, String componentNameLeft, String componentNameRight, 
			DataCollection collection) {
		super(collector, connection, listener, transientStandardName, gridNameLeft,
				gridNameRight, collection);
		this.componentNameLeft = componentNameLeft;
		this.componentNameRight = componentNameRight;
		createLayout();
	}

	@Override
	protected void collect() {
		// list of all interpolations with their parameters
		List<AbstractInterpolation> interpolations = getInterpolations();
		
		boolean useSourceMaskParameter = useSourceMaskCheckBox.isSelected();
		boolean useTargetMastParameter = useTargetMaskCheckBox.isSelected();
		GuiController.getInstance().setCouplingData(connection, useSourceMaskParameter, 
				useTargetMastParameter, interpolations);
		
		//TODO fix updating values of all components of panel (interpolationDoneBy is not updated for sure)
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_INTERPOLATION);

		// center
		JPanel center = createCenterPanel();
		
		// center: interpolation done by
		JPanel interpolationDoneBy = createInterpolationDoneByPanel();
		center.add(interpolationDoneBy);

		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationMethodOptionsPanel();
		center.add(interpolationMethods);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
		pack();
	}
	
	private JPanel createInterpolationDoneByPanel() {
		// the panel and its layout
		JPanel interpolationDoneByPanel = new JPanel();
		interpolationDoneByPanel.setLayout(new BoxLayout(
				interpolationDoneByPanel, BoxLayout.Y_AXIS));
		
		// label
		JLabel instructionLabel = new JLabel("Which component does the interpolation?");
		instructionLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		interpolationDoneByPanel.add(instructionLabel);
		
		// intermediate panel to hold the 2 checkboxes horizontally
		JPanel intermediatePanel = new JPanel();
		
		// option: left component
		String labelLeft = (connection.getSourceAlign() == Align.LEFT) 
				? (componentNameLeft + " (source)")
				: (componentNameLeft + " (target)");
		JRadioButton left = new JRadioButton(labelLeft);
		intermediatePanel.add(left);
		
		// option: right component
		String labelRight = (connection.getSourceAlign() == Align.RIGHT) 
				? (componentNameRight + " (source)") 
				: (componentNameRight + " (target)");
		JRadioButton right = new JRadioButton(labelRight);
		intermediatePanel.add(right);
		
		// group them
		ButtonGroup group = new ButtonGroup();
	    group.add(left);
	    group.add(right);
	    
	    // check them according to the model data
	    switch (collection.interpolationDoneBy) {
	    case 1:
	    	left.setSelected(true);
	    	break;
	    case 2:
	    	right.setSelected(true);
	    }
		
		interpolationDoneByPanel.add(intermediatePanel);
		return interpolationDoneByPanel;
	}

	private JPanel createInterpolationMethodOptionsPanel() {
		// intermediate JPanel to hold the label and "more" Button
		JPanel intermediatePanel = new JPanel();
		intermediatePanel.setLayout(new BoxLayout(intermediatePanel, BoxLayout.PAGE_AXIS));
		
		// label
		JLabel chooseLabel = new JLabel("Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(5, 5, 0, 5));
		intermediatePanel.add(chooseLabel);
		
		// use source mask parameter
		JPanel useSourceMaskPanel = new JPanel();
		useSourceMaskPanel.add(new JLabel(LABEL_USE_SOURCE_MASK));
		
		this.useSourceMaskCheckBox = new JCheckBox();
		useSourceMaskCheckBox.setSelected(collection.useSourceMask);
		useSourceMaskPanel.add(useSourceMaskCheckBox);
		intermediatePanel.add(useSourceMaskPanel);
		
		// use target mask parameter
		JPanel useTargetMaskPanel = new JPanel();
		useTargetMaskPanel.add(new JLabel(LABEL_USE_TARGET_MASK));
		
		this.useTargetMaskCheckBox = new JCheckBox();
		useTargetMaskCheckBox.setSelected(collection.useTargetMask);
		useTargetMaskPanel.add(useTargetMaskCheckBox);
		intermediatePanel.add(useTargetMaskPanel);
		
		
		// the interpolation options panel and its layout
		interpolationOptionsPanel = new JPanel();
		interpolationOptionsPanel.setLayout(new BoxLayout(interpolationOptionsPanel, BoxLayout.PAGE_AXIS));
		
		if (collection.interpolations != null && collection.interpolations.size() > 0) {
			for (AbstractInterpolation interpolation : collection.interpolations) {
				addInterpolationOptionPanel(new InterpolationOptionPanel(this, interpolations++, interpolation));
			}
		} else {
			// provide 3 options
			addInterpolationOptionPanel(new InterpolationOptionPanel(this, interpolations++));
			addInterpolationOptionPanel(new InterpolationOptionPanel(this, interpolations++));
			addInterpolationOptionPanel(new InterpolationOptionPanel(this, interpolations++));
		}
		
		// add them to the intermediate panel
		intermediatePanel.add(interpolationOptionsPanel);

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);
		newButton.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				addInterpolationOptionPanel(new InterpolationOptionPanel(
						InterpolationTabPanel.this, interpolations++));
				update();
			}
		});
		intermediatePanel.add(newButton);

		return intermediatePanel;
	}

	private void addInterpolationOptionPanel(InterpolationOptionPanel panel) {
		interpolationOptionsPanel.add(panel);
		interpolationOptionPanels.add(panel);
	}

	@Override
	public void update() {
		listener.updateWindowSize();
	}

	private List<AbstractInterpolation> getInterpolations() {
		List<AbstractInterpolation> interpolations = new ArrayList<AbstractInterpolation>();
		for (InterpolationOptionPanel panel : interpolationOptionPanels) {
			interpolations.add(panel.getActiveInterpolation());
		}
		return interpolations;
	}
}
