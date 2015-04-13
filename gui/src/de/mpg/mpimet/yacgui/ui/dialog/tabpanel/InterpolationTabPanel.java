package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.List;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.model.Connection;
import de.mpg.mpimet.yacgui.model.Model.CouplingData;
import de.mpg.mpimet.yacgui.ui.dialog.collector.Collector;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.InterpolationPanel.InterpolationUpdateListener;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;

public class InterpolationTabPanel extends TabPanel implements InterpolationUpdateListener {

	private static final long serialVersionUID = -7108123285574614990L;

	private static final String LABEL_USE_SOURCE_MASK = "Use source mask: ";
	private static final String LABEL_USE_TARGET_MASK = "Use target mask: ";

	private JPanel interpltnsContainerPanel;
	private List<InterpolationPanel> interpolationPanelsList = new ArrayList<InterpolationPanel>();
	
	private int interpNumber = 0;

	private JCheckBox useSourceMaskCheckBox;
	private JCheckBox useTargetMaskCheckBox;

	public InterpolationTabPanel(Collector collector, Connection connection, WindowSizeListener listener, 
			String dialogDescription, CouplingData couplingData) {
		super(collector, connection, listener, dialogDescription, couplingData);
		createLayout();
	}

	@Override
	protected void collect() {
		// list of all interpolations with their parameters
		List<Interpolation> interpolations = getInterpolations();
		
		boolean useSourceMaskParameter = useSourceMaskCheckBox.isSelected();
		boolean useTargetMastParameter = useTargetMaskCheckBox.isSelected();
		GuiController.getInstance().setCouplingData(useSourceMaskParameter, useTargetMastParameter,
				interpolations);
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel();

		// center
		JPanel center = createCenterPanel();
		
		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationPanels();
		center.add(interpolationMethods);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
		pack();
	}
	
	private JPanel createInterpolationPanels() {
		// intermediate JPanel to hold the label and "more" Button
		JPanel intermediatePanel = new JPanel();
		intermediatePanel.setLayout(new BoxLayout(intermediatePanel, BoxLayout.PAGE_AXIS));
		
		// label
		JLabel chooseLabel = new JLabel("Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(0, 5, 0, 5));
		intermediatePanel.add(chooseLabel);
		
		// use source mask parameter
		JPanel useSourceMaskPanel = new JPanel();
		useSourceMaskPanel.add(new JLabel(LABEL_USE_SOURCE_MASK));
		this.useSourceMaskCheckBox = new JCheckBox();
		useSourceMaskCheckBox.setSelected(couplingData.useSourceMask);
		useSourceMaskPanel.add(useSourceMaskCheckBox);
		intermediatePanel.add(useSourceMaskPanel);
		
		// use target mask parameter
		JPanel useTargetMaskPanel = new JPanel();
		useTargetMaskPanel.add(new JLabel(LABEL_USE_TARGET_MASK));
		this.useTargetMaskCheckBox = new JCheckBox();
		useTargetMaskCheckBox.setSelected(couplingData.useTargetMask);
		useTargetMaskPanel.add(useTargetMaskCheckBox);
		intermediatePanel.add(useTargetMaskPanel);
		
		
		// the interpolation options panel and its layout
		interpltnsContainerPanel = new JPanel();
		interpltnsContainerPanel.setLayout(new BoxLayout(interpltnsContainerPanel, BoxLayout.PAGE_AXIS));
		
		if (couplingData.interpolations != null && couplingData.interpolations.size() > 0) {
			for (Interpolation interpolation : couplingData.interpolations) {
				addInterpolationOptionPanel(new InterpolationPanel(this, interpNumber++, interpolation));
			}
		} 
		
		while (interpolationPanelsList.size() < 3) { //by default three interpolation to be shown
			addInterpolationOptionPanel(new InterpolationPanel(this, interpNumber++));
		}
		
		// add them to the intermediate panel
		intermediatePanel.add(interpltnsContainerPanel);

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);
		newButton.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				addInterpolationOptionPanel(new InterpolationPanel(InterpolationTabPanel.this, interpNumber++));
				onInterpolationUpdate();
			}
		});
		intermediatePanel.add(newButton);

		return intermediatePanel;
	}

	private void addInterpolationOptionPanel(InterpolationPanel panel) {
		interpltnsContainerPanel.add(panel);
		interpolationPanelsList.add(panel);
	}

	@Override
	public void onInterpolationUpdate() {
		windowSizeListener.updateWindowSize();
	}

	private List<Interpolation> getInterpolations() {
		List<Interpolation> interpolations = new ArrayList<Interpolation>();
		for (InterpolationPanel panel : interpolationPanelsList) {
			Interpolation interpolation = panel.getInterpolation();
			if (interpolation != null) {
				interpolations.add(interpolation);
			}
		}
		return interpolations;
	}
}
