package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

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

import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.InterpolationPanel.InterpolationUpdateListener;
import de.mpg.mpimet.yacgui.xml.TransientCouple;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;

public class InterpolationsTab extends AbstractTab implements InterpolationUpdateListener {
	
	private static final long serialVersionUID = -7108123285574614990L;

	private static final String LABEL_USE_SOURCE_MASK = "Use source mask: ";
	private static final String LABEL_USE_TARGET_MASK = "Use target mask: ";

	private static final int DEFAULT_INTERPOLATIONS_NUMBER = 3;

	private JPanel interpltnsContainerPanel;
	private List<InterpolationPanel> interpolationPanelsList = new ArrayList<InterpolationPanel>();
	
	private int interpNumber = 0;

	private JCheckBox useSourceMaskCheckBox;
	private JCheckBox useTargetMaskCheckBox;

	public InterpolationsTab(OnSaveButtonClickListener onSaveButtonClickListener, 
			WindowSizeListener listener, String dialogDescription, TransientCouple transientCouple) {
		super(onSaveButtonClickListener, listener, dialogDescription, transientCouple);
		createLayout();
	}

	public void collectData() {
		transientCouple.setUseSourceMask(useSourceMaskCheckBox.isSelected());
		transientCouple.setUseTargetMask(useTargetMaskCheckBox.isSelected());
		transientCouple.setInterpolations(getInterpolations());
	}

	@Override
	protected JPanel createCenterPanel() {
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
		useSourceMaskCheckBox.setSelected(transientCouple.getUseSourceMask());
		useSourceMaskPanel.add(useSourceMaskCheckBox);
		intermediatePanel.add(useSourceMaskPanel);
		
		// use target mask parameter
		JPanel useTargetMaskPanel = new JPanel();
		useTargetMaskPanel.add(new JLabel(LABEL_USE_TARGET_MASK));
		this.useTargetMaskCheckBox = new JCheckBox();
		useTargetMaskCheckBox.setSelected(transientCouple.getUseTargetMask());
		useTargetMaskPanel.add(useTargetMaskCheckBox);
		intermediatePanel.add(useTargetMaskPanel);
		
		
		// the interpolation options panel and its layout
		interpltnsContainerPanel = new JPanel();
		interpltnsContainerPanel.setLayout(new BoxLayout(interpltnsContainerPanel, BoxLayout.PAGE_AXIS));
		
		if (transientCouple.getInterpolations() != null && transientCouple.getInterpolations().size() > 0) {
			for (Interpolation interpolation : transientCouple.getInterpolations()) {
				addInterpolationPanel(new InterpolationPanel(this, interpNumber++, interpolation));
			}
		} 
		
		while (interpolationPanelsList.size() < DEFAULT_INTERPOLATIONS_NUMBER) {
			addInterpolationPanel(new InterpolationPanel(this, interpNumber++));
		}
		
		// add them to the intermediate panel
		intermediatePanel.add(interpltnsContainerPanel);

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);
		newButton.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				addInterpolationPanel(new InterpolationPanel(InterpolationsTab.this, interpNumber++));
				onInterpolationUpdate();
			}
		});
		intermediatePanel.add(newButton);

		return intermediatePanel;
	}

	private void addInterpolationPanel(InterpolationPanel panel) {
		interpltnsContainerPanel.add(panel);
		interpolationPanelsList.add(panel);
	}

	@Override
	public void onInterpolationUpdate() {
		windowSizeListener.updateWindowSize();
	}
	
	@Override
	public void onInterpolationRemoved(InterpolationPanel panel) {
		if (interpolationPanelsList.size() > DEFAULT_INTERPOLATIONS_NUMBER) {
			//get the index of panel in the list
			int index = interpolationPanelsList.indexOf(panel);
			
			interpolationPanelsList.remove(panel);
			interpltnsContainerPanel.remove(panel);
			
			//update indexes of all next interpolation panels
			int i = index;
			for (; i < interpolationPanelsList.size(); i++) {
				interpolationPanelsList.get(i).setNewIndex(i);
			}
			interpNumber = i;
			
			onInterpolationUpdate();
		}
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
